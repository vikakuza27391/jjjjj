#include "parser.h"
#include <iostream>
#include <algorithm>
#include <stdexcept>
#include <set>

Parser::Parser(ScannerSyntax& scanner) : scanner(scanner) {
	advance();
}

void Parser::advance() {
	currentToken = scanner.getNextToken();
}

void Parser::addError(const std::string& message) {
	if (currentToken.type == TokenType::END_OF_FILE && !errors.empty() && errors.back().find("unexpected end of file") != std::string::npos) {
		return;
	}
	if (!errors.empty() &&
		errors.back().find("line " + std::to_string(currentToken.line) + ", near '" + currentToken.lexeme) != std::string::npos &&
		errors.back().find(message) != std::string::npos) {
		return;
	}
	errors.push_back("Line " + std::to_string(currentToken.line) + ": " + message);
}

const std::vector<std::string>& Parser::getErrors() const {
	return errors;
}

bool Parser::hasErrors() const {
	return !errors.empty();
}

bool Parser::matchAndAdvance(TokenType type) {
	if (currentToken.type == type) {
		advance();
		return true;
	}
	return false;
}

void Parser::synchronize(const std::vector<TokenType>& syncTokens) {
	std::set<TokenType> syncSet(syncTokens.begin(), syncTokens.end());
	syncSet.insert(TokenType::SEMICOLON);
	syncSet.insert(TokenType::BEGIN);
	syncSet.insert(TokenType::END);
	syncSet.insert(TokenType::VAR);
	syncSet.insert(TokenType::ID);
	syncSet.insert(TokenType::END_OF_FILE);

	while (currentToken.type != TokenType::END_OF_FILE && syncSet.find(currentToken.type) == syncSet.end()) {
		advance();
	}
}

std::unique_ptr<ASTNode> Parser::parse() {
	auto result = parseProcedure();

	if (hasErrors()) {
		std::cout << "\nFound " << errors.size() << " error(s)\n";
	}

	return result;
}

// Procedure → Begin Descriptions BEGIN Operators End
std::unique_ptr<ASTNode> Parser::parseProcedure() {
	int procedureLine = currentToken.line;

	// Сначала парсим Begin (procedure ProcedureName ;)
	auto beginNode = parseBegin();
	if (!beginNode) {
		return nullptr;
	}

	// Затем парсим Descriptions (если есть)
	std::unique_ptr<ASTNode> descriptionsNode = nullptr;
	if (currentToken.type == TokenType::VAR) {
		descriptionsNode = parseDescriptions();
	}

	// Теперь ожидаем begin
	if (!matchAndAdvance(TokenType::BEGIN)) {
		addError("Expected 'begin'");
		synchronize({ TokenType::ID, TokenType::END, TokenType::END_OF_FILE });
		return nullptr;
	}

	// Создаем узел Procedure
	auto procedureNode = std::make_unique<ASTNode>(ASTNodeType::Procedure, "", procedureLine);
	procedureNode->addChild(std::move(beginNode));

	// Добавляем Descriptions если есть
	if (descriptionsNode) {
		procedureNode->addChild(std::move(descriptionsNode));
	}

	// Парсим Operators
	auto operatorsNode = parseOperators();
	if (operatorsNode) {
		procedureNode->addChild(std::move(operatorsNode));
	}

	// Парсим End
	auto endNode = parseEnd();
	if (!endNode) {
		return nullptr;
	}
	procedureNode->addChild(std::move(endNode));

	auto programNode = std::make_unique<ASTNode>(ASTNodeType::Program, "", procedureLine);
	programNode->addChild(std::move(procedureNode));

	return programNode;
}

// Begin → procedure ProcedureName ;
std::unique_ptr<ASTNode> Parser::parseBegin() {
	int beginLine = currentToken.line;

	if (!matchAndAdvance(TokenType::PROCEDURE)) {
		addError("Expected 'procedure'");
		synchronize({ TokenType::ID, TokenType::BEGIN, TokenType::END_OF_FILE });
		return nullptr;
	}

	auto beginNode = std::make_unique<ASTNode>(ASTNodeType::Begin, "", beginLine);

	// ProcedureName → Id
	if (currentToken.type != TokenType::ID) {
		addError("Expected procedure name");
		synchronize({ TokenType::SEMICOLON, TokenType::BEGIN, TokenType::END_OF_FILE });
		return nullptr;
	}

	auto procedureNameNode = std::make_unique<ASTNode>(ASTNodeType::ProcedureName, currentToken.lexeme, currentToken.line);
	advance();
	beginNode->addChild(std::move(procedureNameNode));

	if (!matchAndAdvance(TokenType::SEMICOLON)) {
		addError("Expected ';' after procedure name");
		synchronize({ TokenType::VAR, TokenType::BEGIN, TokenType::END_OF_FILE });
	}

	return beginNode;
}

// End → end
std::unique_ptr<ASTNode> Parser::parseEnd() {
	int endLine = currentToken.line;

	if (matchAndAdvance(TokenType::END)) {
		// Грамматика не требует точки с запятой после end, но если она есть - пропускаем
		if (currentToken.type == TokenType::SEMICOLON) {
			advance();
		}
		return std::make_unique<ASTNode>(ASTNodeType::End, "", endLine);
	}

	addError("Expected 'end'");
	synchronize({ TokenType::END_OF_FILE });
	return nullptr;
}

// Descriptions → var DescrList (может быть пустым)
std::unique_ptr<ASTNode> Parser::parseDescriptions() {
	int varLine = currentToken.line;

	if (!matchAndAdvance(TokenType::VAR)) {
		return nullptr;
	}

	auto descriptionsNode = std::make_unique<ASTNode>(ASTNodeType::Descriptions, "", varLine);

	// DescrList → Descr | Descr DescrList
	auto descrListNode = parseDescrList();
	if (descrListNode) {
		descriptionsNode->addChild(std::move(descrListNode));
	}
	else {
		addError("Expected variable declarations after 'var'");
		return nullptr;
	}

	return descriptionsNode;
}

// DescrList → Descr | Descr DescrList
std::unique_ptr<ASTNode> Parser::parseDescrList() {
	auto descrListNode = std::make_unique<ASTNode>(ASTNodeType::DescrList, "", currentToken.line);

	// Первое описание
	auto descrNode = parseDescr();
	if (!descrNode) {
		return nullptr;
	}
	descrListNode->addChild(std::move(descrNode));

	// Дополнительные описания (рекурсивно)
	while (currentToken.type == TokenType::ID) {
		auto nextDescr = parseDescr();
		if (nextDescr) {
			descrListNode->addChild(std::move(nextDescr));
		}
		else {
			break;
		}
	}

	return descrListNode;
}

// Descr → VarList : Type ;
std::unique_ptr<ASTNode> Parser::parseDescr() {
	int descrLine = currentToken.line;  // Сохраняем номер строки для всего объявления

	// Сначала читаем список переменных
	std::vector<std::string> variableNames;

	// Собираем имена переменных
	while (true) {
		if (currentToken.type == TokenType::ID) {
			variableNames.push_back(currentToken.lexeme);
			advance();
		}
		else {
			if (variableNames.empty()) {
				addError("Expected identifier in variable list");
				return nullptr;
			}
			break;
		}

		if (currentToken.type == TokenType::COMMA) {
			advance();
			if (currentToken.type != TokenType::ID) {
				addError("Expected identifier after ','");
				return nullptr;
			}
		}
		else {
			break;
		}
	}

	// Создаем узел VarList
	auto varListNode = std::make_unique<ASTNode>(ASTNodeType::VarList, "", descrLine);
	for (const auto& varName : variableNames) {
		varListNode->addChild(std::make_unique<ASTNode>(ASTNodeType::Identifier, varName, descrLine));
	}

	if (!matchAndAdvance(TokenType::COLON)) {
		addError("Expected ':' after variable list");
		synchronize({ TokenType::INTEGER, TokenType::CHAR, TokenType::SEMICOLON, TokenType::BEGIN, TokenType::END, TokenType::END_OF_FILE });
		return nullptr;
	}

	// Type → integer | char
	std::string typeName;
	int typeLine = currentToken.line;

	if (currentToken.type == TokenType::INTEGER) {
		typeName = "integer";
		advance();
	}
	else if (currentToken.type == TokenType::CHAR) {
		typeName = "char";
		advance();
	}
	else {
		addError("Expected 'integer' or 'char'");
		synchronize({ TokenType::SEMICOLON, TokenType::BEGIN, TokenType::END, TokenType::END_OF_FILE });
		return nullptr;
	}

	// НЕМЕДЛЕННО добавляем переменные в таблицу символов
	for (const auto& varName : variableNames) {
		try {
			declareVariable(varName, typeName, descrLine);
		}
		catch (const std::runtime_error& e) {
			addError("Semantic error: " + std::string(e.what()));
		}
	}

	// Создаем узел Descr
	auto descrNode = std::make_unique<ASTNode>(ASTNodeType::Descr, "", descrLine);
	descrNode->addChild(std::move(varListNode));
	descrNode->addChild(std::make_unique<ASTNode>(ASTNodeType::Type, typeName, typeLine));

	if (!matchAndAdvance(TokenType::SEMICOLON)) {
		addError("Expected ';' after type declaration");
		synchronize({ TokenType::ID, TokenType::BEGIN, TokenType::END, TokenType::END_OF_FILE });
	}

	return descrNode;
}

// Operators → Op | Op Operators
std::unique_ptr<ASTNode> Parser::parseOperators() {
	auto operatorsNode = std::make_unique<ASTNode>(ASTNodeType::Operators, "", currentToken.line);

	// Парсим хотя бы один оператор
	auto opNode = parseOp();
	if (!opNode) {
		return nullptr;
	}
	operatorsNode->addChild(std::move(opNode));

	// Парсим дополнительные операторы
	while (currentToken.type == TokenType::ID) {
		auto nextOp = parseOp();
		if (nextOp) {
			operatorsNode->addChild(std::move(nextOp));
		}
		else {
			break;
		}
	}

	return operatorsNode;
}

// Op → Id := NumExpr ; | Id := StringExpr ;
std::unique_ptr<ASTNode> Parser::parseOp() {
	int opLine = currentToken.line;

	if (currentToken.type != TokenType::ID) {
		return nullptr;
	}

	std::string varName = currentToken.lexeme;
	int idLine = currentToken.line;
	auto idNode = std::make_unique<ASTNode>(ASTNodeType::Identifier, varName, idLine);
	advance();

	if (!matchAndAdvance(TokenType::ASSIGN_OP)) {
		// Это не оператор присваивания
		return nullptr;
	}

	// Проверяем, объявлена ли переменная
	std::string expectedType = "unknown";
	bool isDeclared = false;

	try {
		expectedType = getVariableType(varName);
		isDeclared = true;
	}
	catch (const std::runtime_error& e) {
		// Переменная не объявлена - это ошибка, но продолжаем парсинг выражения
		addError("Semantic error: " + std::string(e.what()));
	}

	std::unique_ptr<ASTNode> exprNode;

	if (isDeclared) {
		if (isNumericType(expectedType)) {
			exprNode = parseNumExpr();
		}
		else if (isCharType(expectedType)) {
			exprNode = parseStringExpr();
		}
	}
	else {
		// Если тип неизвестен, пробуем оба варианта
		exprNode = parseNumExpr();
		if (!exprNode) {
			exprNode = parseStringExpr();
		}
	}

	if (!exprNode) {
		addError("Expected expression after ':='");
		synchronize({ TokenType::SEMICOLON, TokenType::ID, TokenType::END, TokenType::END_OF_FILE });
		return nullptr;
	}

	// Проверяем соответствие типов только если переменная объявлена
	if (isDeclared) {
		std::string actualType = getExpressionType(exprNode);
		if (actualType != "error" && actualType != "unknown" && actualType != expectedType) {
			addError("Type mismatch in assignment: expected '" + expectedType + "', got '" + actualType + "'");
		}
	}

	auto opNode = std::make_unique<ASTNode>(ASTNodeType::Op, "", opLine);
	opNode->addChild(std::move(idNode));
	opNode->addChild(std::move(exprNode));

	// Точка с запятой не обязательна по грамматике, но если есть - пропускаем
	if (currentToken.type == TokenType::SEMICOLON) {
		advance();
	}

	return opNode;
}

// NumExpr → SimpleNumExpr | SimpleNumExpr + Expr | SimpleNumExpr - Expr
std::unique_ptr<ASTNode> Parser::parseNumExpr() {
	auto left = parseSimpleNumExpr();
	if (!left) return nullptr;

	while (currentToken.type == TokenType::PLUS_OP || currentToken.type == TokenType::MINUS_OP) {
		TokenType opType = currentToken.type;
		int opLine = currentToken.line;
		std::string opValue = (opType == TokenType::PLUS_OP) ? "+" : "-";
		advance();

		auto right = parseSimpleNumExpr();
		if (!right) {
			addError("Expected expression after operator");
			synchronize({ TokenType::SEMICOLON, TokenType::END, TokenType::END_OF_FILE });
			return nullptr;
		}

		auto binOpNode = std::make_unique<ASTNode>(ASTNodeType::BinaryOperator, opValue, opLine);
		binOpNode->addChild(std::move(left));
		binOpNode->addChild(std::move(right));
		left = std::move(binOpNode);
	}

	auto numExprNode = std::make_unique<ASTNode>(ASTNodeType::NumExpr, "", currentToken.line);
	numExprNode->addChild(std::move(left));
	return numExprNode;
}

// SimpleNumExpr → Id | Const | ( NumExpr )
std::unique_ptr<ASTNode> Parser::parseSimpleNumExpr() {
	int line = currentToken.line;

	if (currentToken.type == TokenType::ID) {
		std::string idName = currentToken.lexeme;
		auto idNode = std::make_unique<ASTNode>(ASTNodeType::Identifier, idName, line);
		advance();

		auto simpleNode = std::make_unique<ASTNode>(ASTNodeType::SimpleNumExpr, "", line);
		simpleNode->addChild(std::move(idNode));
		return simpleNode;
	}
	else if (currentToken.type == TokenType::CONST) {
		auto constNode = std::make_unique<ASTNode>(ASTNodeType::IntegerConstant, currentToken.lexeme, line);
		advance();

		auto simpleNode = std::make_unique<ASTNode>(ASTNodeType::SimpleNumExpr, "", line);
		simpleNode->addChild(std::move(constNode));
		return simpleNode;
	}
	else if (currentToken.type == TokenType::LPAREN) {
		advance(); // пропускаем '('

		auto numExpr = parseNumExpr();
		if (!numExpr) {
			addError("Expected numeric expression inside parentheses");
			return nullptr;
		}

		if (!matchAndAdvance(TokenType::RPAREN)) {
			addError("Expected ')' after expression");
			synchronize({ TokenType::SEMICOLON, TokenType::END, TokenType::END_OF_FILE });
		}

		auto simpleNode = std::make_unique<ASTNode>(ASTNodeType::SimpleNumExpr, "", line);
		simpleNode->addChild(std::move(numExpr));
		return simpleNode;
	}

	addError("Expected identifier, constant or '(' in numeric expression");
	return nullptr;
}

// StringExpr → SimpleStringExpr | SimpleStringExpr + StringExpr
std::unique_ptr<ASTNode> Parser::parseStringExpr() {
	auto left = parseSimpleStringExpr();
	if (!left) return nullptr;

	while (currentToken.type == TokenType::PLUS_OP) {
		int opLine = currentToken.line;
		advance();

		auto right = parseSimpleStringExpr();
		if (!right) {
			addError("Expected string expression after '+'");
			synchronize({ TokenType::SEMICOLON, TokenType::END, TokenType::END_OF_FILE });
			return nullptr;
		}

		auto binOpNode = std::make_unique<ASTNode>(ASTNodeType::BinaryOperator, "+", opLine);
		binOpNode->addChild(std::move(left));
		binOpNode->addChild(std::move(right));
		left = std::move(binOpNode);
	}

	auto stringExprNode = std::make_unique<ASTNode>(ASTNodeType::StringExpr, "", currentToken.line);
	stringExprNode->addChild(std::move(left));
	return stringExprNode;
}

// SimpleStringExpr → string_const
std::unique_ptr<ASTNode> Parser::parseSimpleStringExpr() {
	int line = currentToken.line;

	if (currentToken.type == TokenType::STRING_CONST) {
		auto strNode = std::make_unique<ASTNode>(ASTNodeType::StringConstant, currentToken.lexeme, line);
		advance();

		auto simpleNode = std::make_unique<ASTNode>(ASTNodeType::SimpleStringExpr, "", line);
		simpleNode->addChild(std::move(strNode));
		return simpleNode;
	}
	else if (currentToken.type == TokenType::ID) {
		std::string idName = currentToken.lexeme;
		auto idNode = std::make_unique<ASTNode>(ASTNodeType::Identifier, idName, line);
		advance();

		auto simpleNode = std::make_unique<ASTNode>(ASTNodeType::SimpleStringExpr, "", line);
		simpleNode->addChild(std::move(idNode));
		return simpleNode;
	}

	addError("Expected string constant or char identifier");
	return nullptr;
}

// Вспомогательные методы
void Parser::addVariablesToSymbolTable(const std::unique_ptr<ASTNode>& varListNode, const std::string& type, int line) {
	if (!varListNode) return;

	for (const auto& child : varListNode->getChildren()) {
		if (child && child->getType() == ASTNodeType::Identifier) {
			try {
				declareVariable(child->getValue(), type, line);
			}
			catch (const std::runtime_error& e) {
				addError("Semantic error: " + std::string(e.what()));
			}
		}
	}
}

std::string Parser::getExpressionType(const std::unique_ptr<ASTNode>& exprNode) {
	if (!exprNode) return "error";

	switch (exprNode->getType()) {
	case ASTNodeType::NumExpr:
	case ASTNodeType::StringExpr:
		if (!exprNode->getChildren().empty()) {
			return getExpressionType(exprNode->getChildren()[0]);
		}
		return "error";

	case ASTNodeType::SimpleNumExpr:
		if (!exprNode->getChildren().empty()) {
			auto& child = exprNode->getChildren()[0];
			if (child->getType() == ASTNodeType::IntegerConstant) {
				return "integer";
			}
			else if (child->getType() == ASTNodeType::Identifier) {
				try {
					return getVariableType(child->getValue());
				}
				catch (const std::runtime_error& e) {
					return "error";
				}
			}
		}
		return "error";

	case ASTNodeType::SimpleStringExpr:
		if (!exprNode->getChildren().empty()) {
			auto& child = exprNode->getChildren()[0];
			if (child->getType() == ASTNodeType::StringConstant) {
				return "char";
			}
			else if (child->getType() == ASTNodeType::Identifier) {
				try {
					return getVariableType(child->getValue());
				}
				catch (const std::runtime_error& e) {
					return "error";
				}
			}
		}
		return "error";

	case ASTNodeType::BinaryOperator:
		if (exprNode->getChildren().size() == 2) {
			std::string leftType = getExpressionType(exprNode->getChildren()[0]);
			std::string rightType = getExpressionType(exprNode->getChildren()[1]);

			if (leftType == "error" || rightType == "error") return "error";

			if (exprNode->getValue() == "+" || exprNode->getValue() == "-") {
				if (leftType == "integer" && rightType == "integer") {
					return "integer";
				}
				else if (leftType == "char" && rightType == "char" && exprNode->getValue() == "+") {
					return "char";
				}
			}
		}
		return "error";

	default:
		return "error";
	}
}

void Parser::declareVariable(const std::string& name, const std::string& type, int line) {
	symbolTable.declareVariable(name, type, line);
}

std::string Parser::getVariableType(const std::string& name) {
	return symbolTable.getVariableType(name);
}

bool Parser::isNumericType(const std::string& type) {
	return type == "integer";
}

bool Parser::isCharType(const std::string& type) {
	return type == "char";
}