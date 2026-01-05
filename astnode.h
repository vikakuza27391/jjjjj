#pragma once
#include <string>
#include <vector>
#include <memory>

enum class ASTNodeType {
	Program,
	Procedure,
	Begin,
	End,
	ProcedureName,
	Descriptions,
	DescrList,
	Descr,
	VarList,
	Type,
	Operators,
	Op,
	NumExpr,
	SimpleNumExpr,
	StringExpr,
	SimpleStringExpr,
	Identifier,
	IntegerConstant,
	StringConstant,
	BinaryOperator,
	Assignment,
	ERROR
};

class ASTNode {
public:
	ASTNode(ASTNodeType type, const std::string& value, int line);

	void addChild(std::unique_ptr<ASTNode> child);
	const std::vector<std::unique_ptr<ASTNode>>& getChildren() const;
	ASTNodeType getType() const;
	const std::string& getValue() const;
	int getLine() const;

	std::string toString(int indent = 0) const;

	// Новые вспомогательные методы
	bool isLeaf() const;
	size_t getChildCount() const;
	const ASTNode* getChild(size_t index) const;

private:
	ASTNodeType type_;
	std::string value_;
	int line_;
	std::vector<std::unique_ptr<ASTNode>> children;
};