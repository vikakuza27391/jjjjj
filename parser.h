#pragma once
#include "scanner_syntax.h"
#include "astnode.h"
#include "symboltable.h"
#include <memory>
#include <vector>
#include <string>

class Parser {
public:
	Parser(ScannerSyntax& scanner);
	std::unique_ptr<ASTNode> parse();
	const std::vector<std::string>& getErrors() const;
	bool hasErrors() const;
	const SymbolTable& getSymbolTable() const { return symbolTable; }

private:
	ScannerSyntax& scanner;
	Token currentToken;
	std::vector<std::string> errors;
	SymbolTable symbolTable;

	void advance();
	void addError(const std::string& message);
	bool matchAndAdvance(TokenType type);
	void synchronize(const std::vector<TokenType>& syncTokens);

	// Методы для грамматики
	std::unique_ptr<ASTNode> parseProcedure();
	std::unique_ptr<ASTNode> parseBegin();           // procedure ProcedureName ;
	std::unique_ptr<ASTNode> parseEnd();
	std::unique_ptr<ASTNode> parseDescriptions();    // var DescrList
	std::unique_ptr<ASTNode> parseDescrList();
	std::unique_ptr<ASTNode> parseDescr();           // VarList : Type ;
	std::unique_ptr<ASTNode> parseOperators();
	std::unique_ptr<ASTNode> parseOp();              // Id := NumExpr ; | Id := StringExpr ;
	std::unique_ptr<ASTNode> parseNumExpr();
	std::unique_ptr<ASTNode> parseSimpleNumExpr();   // Id | Const | ( NumExpr )
	std::unique_ptr<ASTNode> parseStringExpr();
	std::unique_ptr<ASTNode> parseSimpleStringExpr(); // string_const | Id

	// Вспомогательные методы
	void addVariablesToSymbolTable(const std::unique_ptr<ASTNode>& varListNode, const std::string& type, int line);
	void declareVariable(const std::string& name, const std::string& type, int line);
	std::string getVariableType(const std::string& name);
	std::string getExpressionType(const std::unique_ptr<ASTNode>& exprNode);
	bool isNumericType(const std::string& type);
	bool isCharType(const std::string& type);
};