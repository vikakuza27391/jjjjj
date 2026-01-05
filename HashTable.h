#pragma once
#include "token.h"
#include <vector>
#include <string>

class HashTable {
public:
	void insert(const Token& token);
	Token* find(const std::string& lexeme);
	void print() const;

private:
	static const int TABLE_SIZE = 100;
	std::vector<Token> table[TABLE_SIZE];

	int hashFunction(const std::string& key) const;
};