#include "astnode.h"
#include <sstream>
#include <string>

ASTNode::ASTNode(ASTNodeType type, const std::string& value, int line)
	: type_(type), value_(value), line_(line) {}

void ASTNode::addChild(std::unique_ptr<ASTNode> child) {
	children.push_back(std::move(child));
}

const std::vector<std::unique_ptr<ASTNode>>& ASTNode::getChildren() const {
	return children;
}

ASTNodeType ASTNode::getType() const {
	return type_;
}

const std::string& ASTNode::getValue() const {
	return value_;
}

int ASTNode::getLine() const {
	return line_;
}

bool ASTNode::isLeaf() const {
	return children.empty();
}

size_t ASTNode::getChildCount() const {
	return children.size();
}

const ASTNode* ASTNode::getChild(size_t index) const {
	if (index < children.size()) {
		return children[index].get();
	}
	return nullptr;
}

std::string ASTNode::toString(int indent) const {
	std::ostringstream oss;
	std::string indentStr(indent, ' ');

	std::string typeStr;
	switch (type_) {
	case ASTNodeType::Program: typeStr = "Program"; break;
	case ASTNodeType::Procedure: typeStr = "Procedure"; break;
	case ASTNodeType::Begin: typeStr = "Begin"; break;
	case ASTNodeType::End: typeStr = "End"; break;
	case ASTNodeType::ProcedureName: typeStr = "ProcedureName"; break;
	case ASTNodeType::Descriptions: typeStr = "Descriptions"; break;
	case ASTNodeType::DescrList: typeStr = "DescrList"; break;
	case ASTNodeType::Descr: typeStr = "Descr"; break;
	case ASTNodeType::VarList: typeStr = "VarList"; break;
	case ASTNodeType::Type: typeStr = "Type"; break;
	case ASTNodeType::Operators: typeStr = "Operators"; break;
	case ASTNodeType::Op: typeStr = "Op"; break;
	case ASTNodeType::NumExpr: typeStr = "NumExpr"; break;
	case ASTNodeType::SimpleNumExpr: typeStr = "SimpleNumExpr"; break;
	case ASTNodeType::StringExpr: typeStr = "StringExpr"; break;
	case ASTNodeType::SimpleStringExpr: typeStr = "SimpleStringExpr"; break;
	case ASTNodeType::Identifier: typeStr = "Identifier"; break;
	case ASTNodeType::IntegerConstant: typeStr = "IntegerConstant"; break;
	case ASTNodeType::StringConstant: typeStr = "StringConstant"; break;
	case ASTNodeType::BinaryOperator: typeStr = "BinaryOperator"; break;
	case ASTNodeType::Assignment: typeStr = "Assignment"; break;
	case ASTNodeType::ERROR: typeStr = "ERROR"; break;
	default: typeStr = "Unknown"; break;
	}

	oss << indentStr << typeStr;

	// Для узлов, у которых есть значение, добавляем его в кавычках
	if (type_ == ASTNodeType::ProcedureName ||
		type_ == ASTNodeType::Identifier ||
		type_ == ASTNodeType::IntegerConstant ||
		type_ == ASTNodeType::StringConstant ||
		type_ == ASTNodeType::BinaryOperator ||
		type_ == ASTNodeType::Type) {

		if (!value_.empty()) {
			oss << " ('" << value_ << "')";
		}
	}

	oss << " [Line: " << line_ << "]";

	// Рекурсивно обрабатываем дочерние узлы
	for (const auto& child : children) {
		if (child) {
			oss << "\n" << child->toString(indent + 2);
		}
	}

	return oss.str();
}