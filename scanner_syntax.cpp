#include "scanner_syntax.h"
#include <cctype>
#include <algorithm>
#include <sstream>
#include <iostream>

ScannerSyntax::ScannerSyntax(const std::string& filename)
	: currentLine(1) {
	inputFile.open(filename);
	if (!inputFile.is_open()) {
		throw std::runtime_error("Cannot open file: " + filename);
	}
	advance();
}

ScannerSyntax::~ScannerSyntax() {
	if (inputFile.is_open()) {
		inputFile.close();
	}
}

void ScannerSyntax::advance() {
	if (inputFile.get(currentChar)) {
		// Чтение успешно
	}
	else {
		currentChar = '\0';
	}
}

char ScannerSyntax::peek() {
	int nextChar = inputFile.peek();
	return (nextChar == EOF) ? '\0' : static_cast<char>(nextChar);
}

bool ScannerSyntax::isAtEnd() {
	return inputFile.eof() || currentChar == '\0';
}

void ScannerSyntax::skipWhitespace() {
	while (!isAtEnd()) {
		if (currentChar == ' ' || currentChar == '\t' || currentChar == '\r') {
			advance();
		}
		else if (currentChar == '\n') {
			currentLine++;
			advance();
		}
		else if (currentChar == '/' && peek() == '/') {
			// Пропускаем однострочный комментарий
			while (!isAtEnd() && currentChar != '\n') {
				advance();
			}
			if (!isAtEnd()) {
				currentLine++;
				advance();
			}
		}
		else {
			break;
		}
	}
}

Token ScannerSyntax::getNextToken() {
	skipWhitespace();

	if (isAtEnd()) {
		return Token(TokenType::END_OF_FILE, "", currentLine);
	}

	if (isdigit(currentChar)) {
		return readNumber();
	}

	if (isalpha(currentChar) || currentChar == '_') {
		return readIdentifierOrKeyword();
	}

	if (currentChar == '"') {
		return readString();
	}

	// Проверяем все операторы
	if (currentChar == ':' || currentChar == '=' || currentChar == '+' ||
		currentChar == '-' || currentChar == ',' || currentChar == ';' ||
		currentChar == '(' || currentChar == ')') {
		return readOperator();
	}

	// Неизвестный символ
	std::string unknown(1, currentChar);
	Token token(TokenType::UNKNOWN, unknown, currentLine);
	advance();
	addToHashTable(token);
	return token;
}

Token ScannerSyntax::peekNextToken() {
	std::streampos pos = inputFile.tellg();
	int savedLine = currentLine;
	char savedChar = currentChar;
	auto savedErrors = errors;
	auto savedHashTable = hashTable;

	Token token = getNextToken();

	inputFile.seekg(pos);
	currentLine = savedLine;
	currentChar = savedChar;
	errors = savedErrors;
	hashTable = savedHashTable;

	return token;
}

Token ScannerSyntax::readNumber() {
	std::string number;
	int startLine = currentLine;

	while (!isAtEnd() && isdigit(currentChar)) {
		number += currentChar;
		advance();
	}

	// Используем реальный номер строки (1-8)
	Token token(TokenType::CONST, number, startLine);
	addToHashTable(token);
	return token;
}

Token ScannerSyntax::readIdentifierOrKeyword() {
	std::string text;
	int startLine = currentLine;

	while (!isAtEnd() && (isalnum(currentChar) || currentChar == '_')) {
		text += currentChar;
		advance();
	}

	// Приводим к нижнему регистру для ключевых слов
	std::string lowerText = text;
	std::transform(lowerText.begin(), lowerText.end(), lowerText.begin(), ::tolower);

	Token token;

	// Ключевые слова с реальными номерами строк
	if (lowerText == "procedure") {
		token = Token(TokenType::PROCEDURE, text, startLine);
	}
	else if (lowerText == "begin") {
		token = Token(TokenType::BEGIN, text, startLine);
	}
	else if (lowerText == "end") {
		token = Token(TokenType::END, text, startLine);
	}
	else if (lowerText == "var") {
		token = Token(TokenType::VAR, text, startLine);
	}
	else if (lowerText == "integer") {
		token = Token(TokenType::INTEGER, text, startLine);
	}
	else if (lowerText == "char") {
		token = Token(TokenType::CHAR, text, startLine);
	}
	else {
		// Идентификатор - используем реальный номер строки
		token = Token(TokenType::ID, text, startLine);
	}

	addToHashTable(token);
	return token;
}

Token ScannerSyntax::readString() {
	std::string str;
	int startLine = currentLine;

	advance(); // Пропускаем начальную кавычку

	while (!isAtEnd() && currentChar != '"') {
		if (currentChar == '\n') {
			// Ошибка: строка не закрыта на той же строке
			std::string errorMsg = "String literal must be terminated on the same line it began: \"" + str;
			errors.push_back("Error on line " + std::to_string(startLine) + ": " + errorMsg);

			Token token(TokenType::STRING_CONST, str, startLine);
			addToHashTable(token);
			return token;
		}
		str += currentChar;
		advance();
	}

	if (currentChar == '"') {
		advance(); // Пропускаем конечную кавычку
		Token token(TokenType::STRING_CONST, "\"" + str + "\"", startLine);
		addToHashTable(token);
		return token;
	}
	else {
		// Неожиданный конец файла
		std::string errorMsg = "String literal must be terminated on the same line it began: \"" + str;
		errors.push_back("Error on line " + std::to_string(startLine) + ": " + errorMsg);

		Token token(TokenType::STRING_CONST, "\"" + str + "\"", startLine);
		addToHashTable(token);
		return token;
	}
}

Token ScannerSyntax::readOperator() {
	int lineNumber = currentLine; // Используем реальный номер строки
	Token token;

	char currentOp = currentChar;

	if (currentOp == ';') {
		advance();
		token = Token(TokenType::SEMICOLON, ";", lineNumber);
	}
	else if (currentOp == ':') {
		advance();
		if (currentChar == '=') {
			advance();
			token = Token(TokenType::ASSIGN_OP, ":=", lineNumber);
		}
		else {
			token = Token(TokenType::COLON, ":", lineNumber);
		}
	}
	else if (currentOp == '=') {
		advance();
		token = Token(TokenType::EQUALS, "=", lineNumber);
	}
	else if (currentOp == '+') {
		advance();
		token = Token(TokenType::PLUS_OP, "+", lineNumber);
	}
	else if (currentOp == '-') {
		advance();
		token = Token(TokenType::MINUS_OP, "-", lineNumber);
	}
	else if (currentOp == ',') {
		advance();
		token = Token(TokenType::COMMA, ",", lineNumber);
	}
	else if (currentOp == '(') {
		advance();
		token = Token(TokenType::LPAREN, "(", lineNumber);
	}
	else if (currentOp == ')') {
		advance();
		token = Token(TokenType::RPAREN, ")", lineNumber);
	}
	else {
		std::string unknown(1, currentOp);
		token = Token(TokenType::UNKNOWN, unknown, lineNumber);
		advance();
	}

	addToHashTable(token);
	return token;
}

void ScannerSyntax::addToHashTable(const Token& token) {
	if (token.type != TokenType::END_OF_FILE && token.type != TokenType::UNKNOWN) {
		std::string key = token.lexeme;
		hashTable[key] = token;
	}
}

const std::unordered_map<std::string, Token>& ScannerSyntax::getHashTable() const {
	return hashTable;
}

const std::vector<std::string>& ScannerSyntax::getErrors() const {
	return errors;
}

bool ScannerSyntax::hasErrors() const {
	return !errors.empty();
}