#pragma once
#include "token.h"
#include <string>
#include <fstream>
#include <unordered_map>
#include <vector>

class ScannerSyntax {
public:
	ScannerSyntax(const std::string& filename);
	~ScannerSyntax();

	Token getNextToken();
	Token peekNextToken();
	const std::unordered_map<std::string, Token>& getHashTable() const;
	const std::vector<std::string>& getErrors() const;
	bool hasErrors() const;

private:
	char currentChar;
	int currentLine;
	std::ifstream inputFile;
	std::unordered_map<std::string, Token> hashTable;
	std::vector<std::string> errors;

	void advance();
	char peek();
	bool isAtEnd();
	void skipWhitespace();

	Token readNumber();
	Token readIdentifierOrKeyword();
	Token readString();
	Token readOperator();
	void addToHashTable(const Token& token);
};