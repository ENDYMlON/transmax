#ifndef TRANSLATOR_H
#define TRANSLATOR_H

#include "Scanner.h"
#include "SymbolTable.h"
#include "StringTable.h"
#include "Atoms.h"
#include <map>
#include <vector>
#include <memory>
#include <iostream>
#include <stdexcept>

class Translator {
protected:
    std::map<Scope, std::vector<std::unique_ptr<Atom>>> _atoms;
    SymbolTable _symTable;
    StringTable _strTable;
    Scanner _scanner;
    Token _currentLexem;
    int _labelCounter;
    Scope _currentScope;
    bool _insideFunction;
    std::map<std::string, Scope> _funcScopes;  // имя функции -> область

    void nextToken();
    void ungetToken(const Token& t);
    std::shared_ptr<MemoryOperand> allocTemp(Scope scope);
    Scope enterScope();
    void exitScope(Scope scope);
    void generateAtom(std::unique_ptr<Atom> atom, Scope scope = GlobalScope);

    void syntaxError(const std::string& message, const std::string& expected = "");
    void lexicalError(const std::string& message);

    void parseProgram();
    void parseDeclareStmt();
    void parseFunctionDef(Token typeToken, const std::string& funcName);
    void parseStmtList();
    void parseStatement();
    void parseAssignment(const std::string& varName);
    void parseCallStmt(const std::string& funcName);
    void parseIfStmt();
    void parseWhileStmt();
    void parseReturnStmt();
    void parseOutStmt();
    void parseBlock();
    void parseInStmt();

    std::shared_ptr<RValue> E();
    std::shared_ptr<RValue> E7();
    std::shared_ptr<RValue> E7_(std::shared_ptr<RValue> p);
    std::shared_ptr<RValue> E6();
    std::shared_ptr<RValue> E6_(std::shared_ptr<RValue> p);
    std::shared_ptr<RValue> E5();
    std::shared_ptr<RValue> E5_(std::shared_ptr<RValue> p);
    std::shared_ptr<RValue> E4();
    std::shared_ptr<RValue> E4_(std::shared_ptr<RValue> p);
    std::shared_ptr<RValue> E3();
    std::shared_ptr<RValue> E3_(std::shared_ptr<RValue> p);
    std::shared_ptr<RValue> E2();
    std::shared_ptr<RValue> E1();

public:
    std::shared_ptr<LabelOperand> newLabel();
    Translator(std::istream& in);
    bool translate();
    void printAtoms(std::ostream& out);
    void printTables(std::ostream& out);
    Token getCurrentLexem() const { return _currentLexem; }
    bool isEOF() const { return _currentLexem.type() == eof; }

    // Новые методы генерации кода
    void saveRegs(std::ostream& stream);
    void loadRegs(std::ostream& stream);
    void generateProlog(std::ostream& stream);
    void generateFunction(std::ostream& stream, const std::string& function);
    void generateCode(std::ostream& stream);
};

#endif