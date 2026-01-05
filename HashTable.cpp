#include "HashTable.h"
#include <iostream>

int HashTable::hashFunction(const std::string& key) const {
	int hash = 0;
	for (char c : key) {
		hash = (hash * 31 + c) % TABLE_SIZE;
	}
	return hash;
}

void HashTable::insert(const Token& token) {
	int index = hashFunction(token.lexeme);

	// Проверяем, есть ли уже такой токен
	for (const auto& t : table[index]) {
		if (t.lexeme == token.lexeme && t.type == token.type) {
			return; // Токен уже существует
		}
	}

	table[index].push_back(token);
}

Token* HashTable::find(const std::string& lexeme) {
	int index = hashFunction(lexeme);

	for (auto& token : table[index]) {
		if (token.lexeme == lexeme) {
			return &token;
		}
	}

	return nullptr;
}

void HashTable::print() const {
	std::cout << "--- Hash Table Contents ---\n";

	for (int i = 0; i < TABLE_SIZE; i++) {
		for (const auto& token : table[i]) {
			std::cout << tokenTypeToString(token.type)
				<< " | " << token.lexeme
				<< " | " << token.line << std::endl;
		}
	}
}