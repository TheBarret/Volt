#include <iostream>
#include <vector>
#include <string>
#include <memory>
#include <stdexcept>
#include "nlohmann/json.hpp"

using json = nlohmann::json;

// Token structure (must match tokenizer)
struct Token {
    std::string type;
    std::string value;
};

void from_json(const json& j, Token& t) {
    j.at("type").get_to(t.type);
    j.at("value").get_to(t.value);
}

// AST Node Types
enum class NodeType {
    Program,
    FunctionDecl,
    Parameter,
    VarDecl,
    Block,
    Return,
    Identifier,
    Literal
};

// Forward declarations
class ASTNode;

// AST Node base class
class ASTNode {
public:
    virtual ~ASTNode() = default;
    virtual json toJSON() const = 0;
    NodeType type;
};

// Specific AST Nodes
class ProgramNode : public ASTNode {
public:
    std::vector<std::unique_ptr<ASTNode>> statements;
    
    ProgramNode() { type = NodeType::Program; }
    
    json toJSON() const override {
        json statements_json = json::array();
        for (const auto& stmt : statements) {
            statements_json.push_back(stmt->toJSON());
        }
        return {
            {"type", "Program"},
            {"body", statements_json}
        };
    }
};

class FunctionDeclNode : public ASTNode {
public:
    std::string returnType;
    std::string name;
    std::vector<std::unique_ptr<ASTNode>> params;
    std::unique_ptr<ASTNode> body;
    
    FunctionDeclNode(std::string rt, std::string n) 
        : returnType(std::move(rt)), name(std::move(n)) { type = NodeType::FunctionDecl; }
    
    json toJSON() const override {
        json params_json = json::array();
        for (const auto& param : params) {
            params_json.push_back(param->toJSON());
        }
        return {
            {"type", "FunctionDecl"},
            {"returnType", returnType},
            {"name", name},
            {"params", params_json},
            {"body", body->toJSON()}
        };
    }
};

class IdentifierNode : public ASTNode {
public:
    std::string name;
    
    IdentifierNode(std::string n) : name(std::move(n)) { type = NodeType::Identifier; }
    
    json toJSON() const override {
        return {
            {"type", "Identifier"},
            {"name", name}
        };
    }
};

class LiteralNode : public ASTNode {
public:
    std::string value;
    std::string valueType;
    
    LiteralNode(std::string v, std::string vt) 
        : value(std::move(v)), valueType(std::move(vt)) { type = NodeType::Literal; }
    
    json toJSON() const override {
        return {
            {"type", "Literal"},
            {"valueType", valueType},
            {"value", value}
        };
    }
};

class BlockNode : public ASTNode {
public:
    std::vector<std::unique_ptr<ASTNode>> statements;
    
    BlockNode() { type = NodeType::Block; }
    
    json toJSON() const override {
        json statements_json = json::array();
        for (const auto& stmt : statements) {
            statements_json.push_back(stmt->toJSON());
        }
        return {
            {"type", "Block"},
            {"body", statements_json}
        };
    }
};

class ReturnNode : public ASTNode {
public:
    std::unique_ptr<ASTNode> argument;
    
    ReturnNode() { type = NodeType::Return; }
    
    json toJSON() const override {
        return {
            {"type", "Return"},
            {"argument", argument ? argument->toJSON() : json(nullptr)}
        };
    }
};

class VarDeclNode : public ASTNode {
public:
    std::string name;
    std::unique_ptr<ASTNode> init;
    
    VarDeclNode(std::string n) : name(std::move(n)) { type = NodeType::VarDecl; }
    
    json toJSON() const override {
        return {
            {"type", "VarDecl"},
            {"name", name},
            {"init", init ? init->toJSON() : json(nullptr)}
        };
    }
};

// Parser class
class Parser {
private:
    std::vector<Token> tokens;
    size_t current = 0;

    const Token& currentToken() const {
        return tokens[current];
    }

    const Token& advance() {
        if (!isAtEnd()) current++;
        return previousToken();
    }

    const Token& previousToken() const {
        return tokens[current - 1];
    }

    bool isAtEnd() const {
        return currentToken().type == "END_OF_FILE";
    }

    bool check(const std::string& type) const {
        if (isAtEnd()) return false;
        return currentToken().type == type;
    }

    bool match(const std::string& type) {
        if (check(type)) {
            advance();
            return true;
        }
        return false;
    }

    const Token& consume(const std::string& type, const std::string& message) {
        if (check(type)) return advance();
        throw std::runtime_error(message);
    }

    // Grammar rules
    std::unique_ptr<ASTNode> parseFunctionDecl() {
        std::string returnType = currentToken().value;
        consume("VOID", "Expected 'void' or 'function'");
        
        Token nameToken = consume("IDENTIFIER", "Expected function name");
        consume("LPAREN", "Expected '(' after function name");
        
        std::vector<std::unique_ptr<ASTNode>> params;
        if (!check("RPAREN")) {
            do {
                if (check("IDENTIFIER")) {
                    Token paramToken = currentToken();
                    params.push_back(std::make_unique<IdentifierNode>(paramToken.value));
                    advance();
                }
            } while (match("COMMA"));
        }
        
        consume("RPAREN", "Expected ')' after parameters");
        auto body = parseBlock();
        
        auto func = std::make_unique<FunctionDeclNode>(returnType, nameToken.value);
        func->params = std::move(params);
        func->body = std::move(body);
        return func;
    }

    std::unique_ptr<ASTNode> parseVarDecl() {
        consume("LET", "Expected 'let'");
        Token nameToken = consume("IDENTIFIER", "Expected variable name");
        
        std::unique_ptr<ASTNode> init = nullptr;
        if (match("EQUALS")) {
            init = parseExpression();
        }
        
        consume("SEMICOLON", "Expected ';' after variable declaration");
        
        auto var = std::make_unique<VarDeclNode>(nameToken.value);
        var->init = std::move(init);
        return var;
    }

    std::unique_ptr<ASTNode> parseBlock() {
        consume("LBRACE", "Expected '{'");
        auto block = std::make_unique<BlockNode>();
        
        while (!check("RBRACE") && !isAtEnd()) {
            block->statements.push_back(parseStatement());
        }
        
        consume("RBRACE", "Expected '}'");
        return block;
    }

    std::unique_ptr<ASTNode> parseReturn() {
        consume("RETURN", "Expected 'return'");
        auto returnNode = std::make_unique<ReturnNode>();
        returnNode->argument = parseExpression();
        consume("SEMICOLON", "Expected ';' after return statement");
        return returnNode;
    }

    std::unique_ptr<ASTNode> parseExpression() {
        if (check("IDENTIFIER")) {
            Token token = currentToken();
            advance();
            return std::make_unique<IdentifierNode>(token.value);
        } else if (check("INT_LITERAL") || check("FLOAT_LITERAL") || check("STRING_LITERAL")) {
            Token token = currentToken();
            std::string valueType = (token.type == "INT_LITERAL") ? "int" : 
                                   (token.type == "FLOAT_LITERAL") ? "float" : "string";
            advance();
            return std::make_unique<LiteralNode>(token.value, valueType);
        }
        throw std::runtime_error("Expected expression");
    }

    std::unique_ptr<ASTNode> parseStatement() {
        if (check("RETURN")) return parseReturn();
        if (check("LET")) return parseVarDecl();
        throw std::runtime_error("Expected statement");
    }

public:
    Parser(std::vector<Token> t) : tokens(std::move(t)) {}

    std::unique_ptr<ProgramNode> parse() {
        auto program = std::make_unique<ProgramNode>();
        
        consume("PROGRAM", "Expected 'program'");
        consume("LBRACE", "Expected '{' after program");
        
        while (!check("RBRACE") && !isAtEnd()) {
            if (check("VOID") || check("FUNCTION")) {
                program->statements.push_back(parseFunctionDecl());
            } else if (check("LET")) {
                program->statements.push_back(parseVarDecl());
            } else {
                advance(); // Skip unexpected tokens or throw error
            }
        }
        
        consume("RBRACE", "Expected '}'");
        return program;
    }
};

int main() {
    try {
        // Read JSON from stdin
        json input_json = json::parse(std::cin);
        std::vector<Token> tokens = input_json.get<std::vector<Token>>();
        
        Parser parser(tokens);
        std::unique_ptr<ProgramNode> ast = parser.parse();
        
        // Output AST as JSON
        std::cout << ast->toJSON().dump(2) << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Parse error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}