#pragma once
#include "astnode.h"
#include "symboltable.h"
#include <vector>
#include <string>
#include <memory>
#include <set>
#include <functional>

class SemanticAnalyzer {
public:
	SemanticAnalyzer(const SymbolTable& symbolTable);

	bool analyze(const std::unique_ptr<ASTNode>& ast);
	const std::vector<std::string>& getErrors() const;
	bool hasErrors() const;

private:
	const SymbolTable& symbolTable;
	std::vector<std::string> errors;

	void addError(const std::string& message, int line);

	// Методы анализа разных типов узлов AST
	void analyzeProgram(const ASTNode* node);
	void analyzeProcedure(const ASTNode* node);
	void analyzeDescriptions(const ASTNode* node);
	void analyzeDescr(const ASTNode* node);
	void analyzeOperators(const ASTNode* node);
	void analyzeOp(const ASTNode* node);
	void analyzeNumExpr(const ASTNode* node);
	void analyzeStringExpr(const ASTNode* node);

	// Вспомогательные методы
	std::string getExpressionType(const ASTNode* node);
	std::string getVariableType(const std::string& name);
	bool isNumericType(const std::string& type);
	bool isCharType(const std::string& type);
	void checkTypeCompatibility(const std::string& expected, const std::string& actual, int line);
};