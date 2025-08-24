#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cctype>
#include <unordered_map>
#include <algorithm>

enum class TokenType {
    PROGRAM, LET, VOID, FUNCTION, RETURN,
    IDENTIFIER,
    INT_LITERAL, FLOAT_LITERAL, STRING_LITERAL,
    LBRACE, RBRACE, LPAREN, RPAREN, COMMA, SEMICOLON, EQUALS,
    COMMENT,
    END_OF_FILE,
    UNKNOWN
};

struct Token {
    TokenType type;
    std::string value;
};

class Tokenizer {
private:
    std::string source;
    size_t pos;
    char current_char;

    void advance() {
        if (pos < source.length()) {
            current_char = source[pos++];
        } else {
            current_char = '\0';
        }
    }

    void skip_whitespace() {
        while (isspace(current_char)) {
            advance();
        }
    }

    void skip_comment() {
        while (current_char != '\n' && current_char != '\0') {
            advance();
        }
    }

    Token read_string() {
        advance(); // consume opening quote
        std::string value;
        while (current_char != '"' && current_char != '\0') {
            if (current_char == '\\') {
                advance(); // skip backslash
				// handle escape sequences here
            }
            value += current_char;
            advance();
        }
        if (current_char == '"') {
            advance(); // consume closing quote
        }
        return {TokenType::STRING_LITERAL, value};
    }

    Token read_number() {
        std::string value;
        bool is_float = false;

        while (isdigit(current_char)) {
            value += current_char;
            advance();
        }

        if (current_char == '.') {
            is_float = true;
            value += current_char;
            advance();
            while (isdigit(current_char)) {
                value += current_char;
                advance();
            }
        }

        return {is_float ? TokenType::FLOAT_LITERAL : TokenType::INT_LITERAL, value};
    }

    Token read_identifier_or_keyword() {
        std::string value;
        while (isalnum(current_char) || current_char == '_') {
            value += current_char;
            advance();
        }

        static const std::unordered_map<std::string, TokenType> keywords = {
            {"program", TokenType::PROGRAM},
            {"let", TokenType::LET},
            {"void", TokenType::VOID},
            {"function", TokenType::FUNCTION},
            {"return", TokenType::RETURN}
        };

        auto it = keywords.find(value);
        if (it != keywords.end()) {
            return {it->second, value};
        }
        return {TokenType::IDENTIFIER, value};
    }

public:
    Tokenizer(const std::string& input) : source(input), pos(0) {
        advance();
    }

    Token getNextToken() {
        while (current_char != '\0') {
            if (isspace(current_char)) {
                skip_whitespace();
                continue;
            }
			
			// Skip comment chars twice
            if (current_char == '/' && pos < source.length() && source[pos] == '/') {
                advance(); advance(); 
                skip_comment();
                continue;
            }

            if (current_char == '"') return read_string();
            if (isdigit(current_char)) return read_number();
            if (isalpha(current_char) || current_char == '_') return read_identifier_or_keyword();

            Token single_char_token;
            switch (current_char) {
                case '{': single_char_token = {TokenType::LBRACE, "{"}; break;
                case '}': single_char_token = {TokenType::RBRACE, "}"}; break;
                case '(': single_char_token = {TokenType::LPAREN, "("}; break;
                case ')': single_char_token = {TokenType::RPAREN, ")"}; break;
                case ',': single_char_token = {TokenType::COMMA,  ","}; break;
                case ';': single_char_token = {TokenType::SEMICOLON, ";"}; break;
                case '=': single_char_token = {TokenType::EQUALS, "="}; break;
                default: single_char_token = {TokenType::UNKNOWN, std::string(1, current_char)};
            }
            advance();
            return single_char_token;
        }
        return {TokenType::END_OF_FILE, ""};
    }
};

std::string tokenTypeToString(TokenType type) {
    switch (type) {
        case TokenType::PROGRAM: 	 	return "PROGRAM";
        case TokenType::LET: 		 	return "LET";
        case TokenType::VOID: 		 	return "VOID";
        case TokenType::FUNCTION: 	 	return "FUNCTION";
        case TokenType::RETURN: 	 	return "RETURN";
        case TokenType::IDENTIFIER:  	return "IDENTIFIER";
        case TokenType::INT_LITERAL:	return "INT_LITERAL";
        case TokenType::FLOAT_LITERAL: 	return "FLOAT_LITERAL";
        case TokenType::STRING_LITERAL: return "STRING_LITERAL";
        case TokenType::LBRACE: 		return "LBRACE";
        case TokenType::RBRACE: 		return "RBRACE";
        case TokenType::LPAREN: 		return "LPAREN";
        case TokenType::RPAREN: 		return "RPAREN";
        case TokenType::COMMA: 			return "COMMA";
        case TokenType::SEMICOLON: 		return "SEMICOLON";
        case TokenType::EQUALS: 		return "EQUALS";
        case TokenType::COMMENT: 		return "COMMENT";
        case TokenType::END_OF_FILE: 	return "END_OF_FILE";
        case TokenType::UNKNOWN: 		return "UNKNOWN";
        default: return "UNKNOWN";
    }
}

std::string escape_json(const std::string &s) {
    std::string output;
    for (char c : s) {
        switch (c) {
            case '"': output += "\\\""; break;
            case '\\': output += "\\\\"; break;
            case '\b': output += "\\b"; break;
            case '\f': output += "\\f"; break;
            case '\n': output += "\\n"; break;
            case '\r': output += "\\r"; break;
            case '\t': output += "\\t"; break;
            default: output += c;
        }
    }
    return output;
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <file>" << std::endl;
        return 1;
    }

    std::ifstream file(argv[1]);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file " << argv[1] << std::endl;
        return 1;
    }

    std::string source((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();

    Tokenizer tokenizer(source);
    std::vector<Token> tokens;

    Token token;
    do {
        token = tokenizer.getNextToken();
        tokens.push_back(token);
    } while (token.type != TokenType::END_OF_FILE);

    std::cout << "[";
    for (size_t i = 0; i < tokens.size(); ++i) {
        const auto& t = tokens[i];
        std::cout << "{\"type\":\"" << tokenTypeToString(t.type) << "\",\"value\":\"" << escape_json(t.value) << "\"}";
        if (i < tokens.size() - 1) std::cout << ",";
    }
    std::cout << "]" << std::endl;

    return 0;
}