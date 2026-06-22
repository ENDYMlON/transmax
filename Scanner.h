#ifndef SCANNER_H
#define SCANNER_H

#include <iostream>
#include <string>

using namespace std;

enum LexemType {
    num, chr, str, id,
    lpar, rpar,
    lbrace, rbrace,
    lbracket, rbracket,
    semicolon, comma, colon,
    opassign,
    opplus, opminus, opmult,
    opnot,
    op_eq, op_ne, op_gt, op_lt, op_ge, op_le,
    op_and, op_or,
    kwchar, kwint, kwif, kwelse, kwreturn, kwwhile, kwout, kwin,
    eof, error
};

class Token {
    LexemType t;
    int val;
    string s;
public:
    Token() : t(error), val(0) {}
    Token(LexemType type);
    Token(LexemType type, int v);
    Token(LexemType type, const string& str);

    LexemType type() const;
    void print(ostream& out) const;
    string getString() const { return s; }
    int getInt() const { return val; }
};

class Scanner {
    istream& in;
    char c;
    void next();
public:
    Scanner(istream& is);
    Token getNextToken();
};

#endif