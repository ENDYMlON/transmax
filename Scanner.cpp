#include "Scanner.h"
#include <cctype>

Token::Token(LexemType type) : t(type), val(0) {}
Token::Token(LexemType type, int v) : t(type), val(v) {}
Token::Token(LexemType type, const string& str) : t(type), val(0), s(str) {}
LexemType Token::type() const { return t; }

void Token::print(ostream& out) const {
    out << "[";
    switch (t) {
    case num: out << "num, " << val; break;
    case chr: out << "chr, '" << (char)val << "'"; break;
    case str: out << "str, '" << s << "'"; break;
    case id:  out << "id, '" << s << "'"; break;
    case kwchar: out << "kwchar"; break;
    case kwint: out << "kwint"; break;
    case kwif: out << "kwif"; break;
    case kwelse: out << "kwelse"; break;
    case kwreturn: out << "kwreturn"; break;
    case kwwhile: out << "kwwhile"; break;
    case kwout: out << "kwout"; break;
    case kwin: out << "kwin"; break;
    case lpar: out << "lpar"; break;
    case rpar: out << "rpar"; break;
    case lbrace: out << "lbrace"; break;
    case rbrace: out << "rbrace"; break;
    case lbracket: out << "lbracket"; break;
    case rbracket: out << "rbracket"; break;
    case semicolon: out << "semicolon"; break;
    case comma: out << "comma"; break;
    case colon: out << "colon"; break;
    case opassign: out << "opassign"; break;
    case opplus: out << "opplus"; break;
    case opminus: out << "opminus"; break;
    case opmult: out << "opmult"; break;
    case opnot: out << "opnot"; break;
    case op_eq: out << "op_eq"; break;
    case op_ne: out << "op_ne"; break;
    case op_gt: out << "op_gt"; break;
    case op_lt: out << "op_lt"; break;
    case op_ge: out << "op_ge"; break;
    case op_le: out << "op_le"; break;
    case op_and: out << "op_and"; break;
    case op_or: out << "op_or"; break;
    case eof: out << "eof"; break;
    case error: out << "error"; break;
    default: out << "unknown"; break;
    }
    out << "]";
}

Scanner::Scanner(istream& is) : in(is) { c = in.get(); }
void Scanner::next() { c = in.get(); }

Token Scanner::getNextToken() {
    while (isspace(c)) next();
    if (in.eof()) return Token(eof);
    if (isdigit(c)) {
        int x = 0;
        while (isdigit(c)) { x = x*10 + (c-'0'); next(); }
        return Token(num, x);
    }
    if (isalpha(c) || c == '_') {
        string s;
        while (isalnum(c) || c == '_') { s += c; next(); }
        if (s == "char") return Token(kwchar);
        if (s == "int") return Token(kwint);
        if (s == "if") return Token(kwif);
        if (s == "else") return Token(kwelse);
        if (s == "return") return Token(kwreturn);
        if (s == "while") return Token(kwwhile);
        if (s == "out") return Token(kwout);
        if (s == "in") return Token(kwin);
        return Token(id, s);
    }
    if (c == '"') {
        string s;
        next();
        while (c != '"' && !in.eof()) { s += c; next(); }
        next();
        return Token(str, s);
    }
    if (c == '\'') {
        next();
        char ch = c;
        next();
        if (c == '\'') { next(); return Token(chr, ch); }
        else return Token(error);
    }
    char cur = c;
    next();
    switch (cur) {
        case '=': if (c == '=') { next(); return Token(op_eq); } else return Token(opassign);
        case '!': if (c == '=') { next(); return Token(op_ne); } else return Token(opnot);
        case '<': if (c == '=') { next(); return Token(op_le); } else return Token(op_lt);
        case '>': if (c == '=') { next(); return Token(op_ge); } else return Token(op_gt);
        case '&': if (c == '&') { next(); return Token(op_and); } else return Token(error);
        case '|': if (c == '|') { next(); return Token(op_or); } else return Token(error);
        case '[': return Token(lbracket);
        case ']': return Token(rbracket);
        case '(': return Token(lpar);
        case ')': return Token(rpar);
        case '{': return Token(lbrace);
        case '}': return Token(rbrace);
        case ';': return Token(semicolon);
        case ',': return Token(comma);
        case ':': return Token(colon);
        case '+': return Token(opplus);
        case '-': return Token(opminus);
        case '*': return Token(opmult);
        default: return Token(error);
    }
}