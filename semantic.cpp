#include "semantic.h"
#include <iostream>
#include <stdexcept>

SemanticAnalyzer::SemanticAnalyzer(const SymbolTable& symbolTable)
	: symbolTable(symbolTable) {}

bool SemanticAnalyzer::analyze(const std::unique_ptr<ASTNode>& ast) {
	if (!ast) {
		addError("AST is empty", 0);
		return false;
	}

	analyzeProgram(ast.get());
	return !hasErrors();
}

const std::vector<std::string>& SemanticAnalyzer::getErrors() const {
	return errors;
}

bool SemanticAnalyzer::hasErrors() const {
	return !errors.empty();
}

void SemanticAnalyzer::addError(const std::string& message, int line) {
	errors.push_back("Semantic error at line " + std::to_string(line) + ": " + message);
}

void SemanticAnalyzer::analyzeProgram(const ASTNode* node) {
	if (node->getType() != ASTNodeType::Program) {
		addError("Expected Program node", node->getLine());
		return;
	}

	for (const auto& child : node->getChildren()) {
		if (child->getType() == ASTNodeType::Procedure) {
			analyzeProcedure(child.get());
		}
	}
}

void SemanticAnalyzer::analyzeProcedure(const ASTNode* node) {
	// Проверяем наличие имени процедуры
	bool hasProcedureName = false;
	for (const auto& child : node->getChildren()) {
		if (child->getType() == ASTNodeType::Begin) {
			for (const auto& grandChild : child->getChildren()) {
				if (grandChild->getType() == ASTNodeType::ProcedureName) {
					hasProcedureName = true;
					break;
				}
			}
		}
	}

	if (!hasProcedureName) {
		addError("Procedure must have a name", node->getLine());
	}

	// Анализируем остальные части процедуры
	for (const auto& child : node->getChildren()) {
		switch (child->getType()) {
		case ASTNodeType::Descriptions:
			analyzeDescriptions(child.get());
			break;
		case ASTNodeType::Operators:
			analyzeOperators(child.get());
			break;
		default:
			break;
		}
	}
}

void SemanticAnalyzer::analyzeDescriptions(const ASTNode* node) {
	for (const auto& child : node->getChildren()) {
		if (child->getType() == ASTNodeType::DescrList) {
			for (const auto& descr : child->getChildren()) {
				analyzeDescr(descr.get());
			}
		}
	}
}

void SemanticAnalyzer::analyzeDescr(const ASTNode* node) {
	// Проверяем, что у узла Descr есть два потомка: VarList и Type
	const auto& children = node->getChildren();
	if (children.size() < 2) {
		addError("Descr node must have VarList and Type children", node->getLine());
		return;
	}

	// Проверяем VarList
	const auto* varList = children[0].get();
	if (varList->getType() != ASTNodeType::VarList) {
		addError("First child of Descr must be VarList", node->getLine());
		return;
	}

	// Проверяем Type
	const auto* typeNode = children[1].get();
	if (typeNode->getType() != ASTNodeType::Type) {
		addError("Second child of Descr must be Type", node->getLine());
		return;
	}

	std::string type = typeNode->getValue();
	if (type != "integer" && type != "char") {
		addError("Invalid type: " + type + ". Must be 'integer' or 'char'", typeNode->getLine());
	}
}

void SemanticAnalyzer::analyzeOperators(const ASTNode* node) {
	for (const auto& child : node->getChildren()) {
		if (child->getType() == ASTNodeType::Op) {
			analyzeOp(child.get());
		}
	}
}

void SemanticAnalyzer::analyzeOp(const ASTNode* node) {
	const auto& children = node->getChildren();
	if (children.size() < 2) {
		addError("Op node must have at least 2 children", node->getLine());
		return;
	}

	// Первый ребенок - идентификатор (левая часть присваивания)
	const auto* identifier = children[0].get();
	if (identifier->getType() != ASTNodeType::Identifier) {
		addError("First child of Op must be Identifier", node->getLine());
		return;
	}

	std::string varName = identifier->getValue();

	// Проверяем, объявлена ли переменная
	std::string varType;
	try {
		varType = getVariableType(varName);
	}
	catch (const std::runtime_error& e) {
		addError(std::string(e.what()), identifier->getLine());
		return;
	}

	// Второй ребенок - выражение
	const auto* exprNode = children[1].get();
	std::string exprType = getExpressionType(exprNode);

	// Проверяем соответствие типов
	if (exprType != "error") {
		checkTypeCompatibility(varType, exprType, node->getLine());
	}

	// Дополнительный анализ для разных типов выражений
	if (exprNode->getType() == ASTNodeType::NumExpr ||
		exprNode->getType() == ASTNodeType::StringExpr) {
		// Рекурсивно анализируем выражение
		if (exprNode->getType() == ASTNodeType::NumExpr) {
			analyzeNumExpr(exprNode);
		}
		else {
			analyzeStringExpr(exprNode);
		}
	}
}

void SemanticAnalyzer::analyzeNumExpr(const ASTNode* node) {
	for (const auto& child : node->getChildren()) {
		if (child->getType() == ASTNodeType::BinaryOperator) {
			// Проверяем бинарный оператор
			const auto& opChildren = child->getChildren();
			if (opChildren.size() == 2) {
				std::string leftType = getExpressionType(opChildren[0].get());
				std::string rightType = getExpressionType(opChildren[1].get());

				if (leftType != "error" && rightType != "error") {
					if (child->getValue() == "+" || child->getValue() == "-") {
						if (leftType != "integer" || rightType != "integer") {
							addError("Numeric operator '" + child->getValue() +
								"' requires integer operands, got " +
								leftType + " and " + rightType,
								child->getLine());
						}
					}
				}
			}
		}
		else if (child->getType() == ASTNodeType::SimpleNumExpr) {
			// Проверяем SimpleNumExpr
			const auto& simpleChildren = child->getChildren();
			if (!simpleChildren.empty()) {
				const auto* inner = simpleChildren[0].get();
				if (inner->getType() == ASTNodeType::Identifier) {
					std::string varName = inner->getValue();
					try {
						std::string type = getVariableType(varName);
						if (!isNumericType(type)) {
							addError("Variable '" + varName + "' with type '" +
								type + "' cannot be used in numeric expression",
								inner->getLine());
						}
					}
					catch (const std::runtime_error& e) {
						addError(std::string(e.what()), inner->getLine());
					}
				}
			}
		}
	}
}

void SemanticAnalyzer::analyzeStringExpr(const ASTNode* node) {
	for (const auto& child : node->getChildren()) {
		if (child->getType() == ASTNodeType::BinaryOperator) {
			// Проверяем бинарный оператор (только + для строк)
			const auto& opChildren = child->getChildren();
			if (opChildren.size() == 2) {
				std::string leftType = getExpressionType(opChildren[0].get());
				std::string rightType = getExpressionType(opChildren[1].get());

				if (leftType != "error" && rightType != "error") {
					if (child->getValue() == "+") {
						if (leftType != "char" || rightType != "char") {
							addError("String concatenation requires char operands, got " +
								leftType + " and " + rightType,
								child->getLine());
						}
					}
					else {
						addError("Operator '" + child->getValue() +
							"' not supported for string expressions",
							child->getLine());
					}
				}
			}
		}
		else if (child->getType() == ASTNodeType::SimpleStringExpr) {
			// Проверяем SimpleStringExpr
			const auto& simpleChildren = child->getChildren();
			if (!simpleChildren.empty()) {
				const auto* inner = simpleChildren[0].get();
				if (inner->getType() == ASTNodeType::Identifier) {
					std::string varName = inner->getValue();
					try {
						std::string type = getVariableType(varName);
						if (!isCharType(type)) {
							addError("Variable '" + varName + "' with type '" +
								type + "' cannot be used in string expression",
								inner->getLine());
						}
					}
					catch (const std::runtime_error& e) {
						addError(std::string(e.what()), inner->getLine());
					}
				}
			}
		}
	}
}

std::string SemanticAnalyzer::getExpressionType(const ASTNode* node) {
	if (!node) return "error";

	switch (node->getType()) {
	case ASTNodeType::IntegerConstant:
		return "integer";

	case ASTNodeType::StringConstant:
		return "char";

	case ASTNodeType::Identifier: {
		try {
			return getVariableType(node->getValue());
		}
		catch (const std::runtime_error&) {
			return "error";
		}
	}

	case ASTNodeType::BinaryOperator: {
		const auto& children = node->getChildren();
		if (children.size() == 2) {
			std::string leftType = getExpressionType(children[0].get());
			std::string rightType = getExpressionType(children[1].get());

			if (leftType == "error" || rightType == "error") return "error";

			if (node->getValue() == "+" || node->getValue() == "-") {
				if (leftType == "integer" && rightType == "integer") {
					return "integer";
				}
				else if (leftType == "char" && rightType == "char" && node->getValue() == "+") {
					return "char";
				}
			}
		}
		return "error";
	}

	case ASTNodeType::NumExpr:
	case ASTNodeType::SimpleNumExpr:
	case ASTNodeType::StringExpr:
	case ASTNodeType::SimpleStringExpr:
		if (!node->getChildren().empty()) {
			return getExpressionType(node->getChildren()[0].get());
		}
		return "error";

	default:
		return "error";
	}
}

std::string SemanticAnalyzer::getVariableType(const std::string& name) {
	return symbolTable.getVariableType(name);
}

bool SemanticAnalyzer::isNumericType(const std::string& type) {
	return type == "integer";
}

bool SemanticAnalyzer::isCharType(const std::string& type) {
	return type == "char";
}

void SemanticAnalyzer::checkTypeCompatibility(const std::string& expected, const std::string& actual, int line) {
	if (expected != actual) {
		addError("Type mismatch: expected '" + expected + "', got '" + actual + "'", line);
	}
}