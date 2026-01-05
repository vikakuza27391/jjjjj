#pragma once
#include "token.h"
#include <string>
#include <fstream>
#include <unordered_map>
#include <vector>
#include <map>

class ScannerLexical {
public:
	ScannerLexical(const std::string& filename);
	~ScannerLexical();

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

	// Статические карты для фиксированных номеров строк
	static std::map<std::string, int> keywordLines;
	static std::map<std::string, int> idLines;
	static std::map<char, int> operatorLines;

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