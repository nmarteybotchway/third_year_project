#include "llvm/ADT/APFloat.h"
#include "llvm/ADT/STLExtras.h"
#include "llvm/IR/BasicBlock.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/DerivedTypes.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/LLVMContext.h"
#include "llvm/IR/LegacyPassManager.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/Type.h"
#include "llvm/IR/Verifier.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/FileSystem.h"
#include "llvm/Support/TargetSelect.h"
#include "llvm/Support/raw_ostream.h"
#include "llvm/Target/TargetMachine.h"
#include "llvm/Target/TargetOptions.h"
#include "llvm/TargetParser/Host.h"
#include <algorithm>
#include <cassert>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <map>
#include <memory>
#include <queue>
#include <string.h>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

using namespace llvm;
using namespace llvm::sys;

FILE *pFile;
static std::string InputFileName;

enum class ErrKind { Lexical, Syntax, Scope, Type, Arity };

struct SourceLocation {
  int line = 0;
  int column = 0;
};

//===----------------------------------------------------------------------===//
// Lexer
//===----------------------------------------------------------------------===//

// The lexer returns one of these for known things.
enum TOKEN_TYPE {

  IDENT = -1,        // [a-zA-Z_][a-zA-Z_0-9]*
  ASSIGN = int('='), // '='

  // delimiters
  LBRA = int('{'),  // left brace
  RBRA = int('}'),  // right brace
  LSQUARE = int('['),
  RSQUARE = int(']'),
  LPAR = int('('),  // left parenthesis
  LBOX = int('['),  // left bracket
  RBOX = int(']'),  // right bracket
  RPAR = int(')'),  // right parenthesis
  SC = int(';'),    // semicolon
  COMMA = int(','), // comma

  // types
  INT_TOK = -2,   // "int"
  VOID_TOK = -3,  // "void"
  FLOAT_TOK = -4, // "float"
  BOOL_TOK = -5,  // "bool"

  // keywords
  EXTERN = -6,  // "extern"
  IF = -7,      // "if"
  ELSE = -8,    // "else"
  WHILE = -9,   // "while"
  RETURN = -10, // "return"
  // TRUE   = -12,     // "true"
  // FALSE   = -13,     // "false"

  // literals
  INT_LIT = -14,   // [0-9]+
  FLOAT_LIT = -15, // [0-9]+.[0-9]+
  BOOL_LIT = -16,  // "true" or "false" key words

  // logical operators
  AND = -17, // "&&"
  OR = -18,  // "||"

  // operators
  PLUS = int('+'),    // addition or unary plus
  MINUS = int('-'),   // substraction or unary negative
  ASTERIX = int('*'), // multiplication
  DIV = int('/'),     // division
  MOD = int('%'),     // modular
  NOT = int('!'),     // unary negation

  // comparison operators
  EQ = -19,      // equal
  NE = -20,      // not equal
  LE = -21,      // less than or equal to
  LT = int('<'), // less than
  GE = -23,      // greater than or equal to
  GT = int('>'), // greater than

  // special tokens
  EOF_TOK = 0, // signal end of file

  // invalid
  INVALID = -100 // signal invalid token
};

// TOKEN class is used to keep track of information about a token
class TOKEN {
public:
  TOKEN() = default;
  int type = -100;
  std::string lexeme;
  int lineNo;
  int columnNo;
  const std::string getIdentifierStr() const;
  const float getFloatVal() const;
  const bool getBoolVal() const;
};

static std::string globalLexeme;
static int lineNo, columnNo;

const std::string TOKEN::getIdentifierStr() const {
  if (type != IDENT) {
    fprintf(stderr, "%d:%d Error: %s\n", lineNo, columnNo,
            "getIdentifierStr called on non-IDENT token");
    exit(2);
  }
  return lexeme;
}

const float TOKEN::getFloatVal() const {
  if (type != FLOAT_LIT) {
    fprintf(stderr, "%d:%d Error: %s\n", lineNo, columnNo,
            "getFloatVal called on non-FLOAT_LIT token");
    exit(2);
  }
  return strtof(lexeme.c_str(), nullptr);
}

const bool TOKEN::getBoolVal() const {
  if (type != BOOL_LIT) {
    fprintf(stderr, "%d:%d Error: %s\n", lineNo, columnNo,
            "getBoolVal called on non-BOOL_LIT token");
    exit(2);
  }
  return (lexeme == "true");
}

[[noreturn]] static void reportError(ErrKind kind, const SourceLocation &where,
                                     const std::string &message) {
  static const char *names[] = {"lexical error", "syntax error", "scope error",
                                "type error", "arity error"};
  if (where.line == 0)
    fprintf(stderr, "%s: %s: %s\n", InputFileName.c_str(),
            names[static_cast<int>(kind)], message.c_str());
  else
    fprintf(stderr, "%s:%d:%d: %s: %s\n", InputFileName.c_str(), where.line,
            where.column, names[static_cast<int>(kind)], message.c_str());
  std::remove("output.ll");
  std::exit(2);
}

[[noreturn]] static void reportError(ErrKind kind, const TOKEN &where,
                                     const std::string &message) {
  reportError(kind, {where.lineNo, where.columnNo}, message);
}

static TOKEN returnTok(std::string lexVal, int tok_type) {
  TOKEN return_tok;
  return_tok.lexeme = lexVal;
  return_tok.type = tok_type;
  return_tok.lineNo = lineNo;
  return_tok.columnNo = columnNo - lexVal.length() - 1;
  return return_tok;
}

// Read file line by line -- or look for \n and if found add 1 to line number
// and reset column number to 0
/// gettok - Return the next token from standard input.
static TOKEN gettok() {

  static int LastChar = ' ';
  static int NextChar = ' ';

  // Skip any whitespace.
  while (isspace(LastChar)) {
    if (LastChar == '\n' || LastChar == '\r') {
      lineNo++;
      columnNo = 1;
    }
    LastChar = getc(pFile);
    columnNo++;
  }

  if (isalpha(LastChar) ||
      (LastChar == '_')) { // identifier: [a-zA-Z_][a-zA-Z_0-9]*
    globalLexeme = LastChar;
    columnNo++;

    while (isalnum((LastChar = getc(pFile))) || (LastChar == '_')) {
      globalLexeme += LastChar;
      columnNo++;
    }

    if (globalLexeme == "int")
      return returnTok("int", INT_TOK);
    if (globalLexeme == "bool")
      return returnTok("bool", BOOL_TOK);
    if (globalLexeme == "float")
      return returnTok("float", FLOAT_TOK);
    if (globalLexeme == "void")
      return returnTok("void", VOID_TOK);
    if (globalLexeme == "bool")
      return returnTok("bool", BOOL_TOK);
    if (globalLexeme == "extern")
      return returnTok("extern", EXTERN);
    if (globalLexeme == "if")
      return returnTok("if", IF);
    if (globalLexeme == "else")
      return returnTok("else", ELSE);
    if (globalLexeme == "while")
      return returnTok("while", WHILE);
    if (globalLexeme == "return")
      return returnTok("return", RETURN);
    if (globalLexeme == "true") {
      //   BoolVal = true;
      return returnTok("true", BOOL_LIT);
    }
    if (globalLexeme == "false") {
      //   BoolVal = false;
      return returnTok("false", BOOL_LIT);
    }
    return returnTok(globalLexeme.c_str(), IDENT);
  }

  if (LastChar == '=') {
    NextChar = getc(pFile);
    if (NextChar == '=') { // EQ: ==
      LastChar = getc(pFile);
      columnNo += 2;
      return returnTok("==", EQ);
    } else {
      LastChar = NextChar;
      columnNo++;
      return returnTok("=", ASSIGN);
    }
  }

  if (LastChar == '{') {
    LastChar = getc(pFile);
    columnNo++;
    return returnTok("{", LBRA);
  }
  if (LastChar == '}') {
    LastChar = getc(pFile);
    columnNo++;
    return returnTok("}", RBRA);
  }
  if (LastChar == '(') {
    LastChar = getc(pFile);
    columnNo++;
    return returnTok("(", LPAR);
  }
  if (LastChar == ')') {
    LastChar = getc(pFile);
    columnNo++;
    return returnTok(")", RPAR);
  }
  if (LastChar == ';') {
    LastChar = getc(pFile);
    columnNo++;
    return returnTok(";", SC);
  }
  if (LastChar == ',') {
    LastChar = getc(pFile);
    columnNo++;
    return returnTok(",", COMMA);
  }

  if (isdigit(LastChar) || LastChar == '.') { // Number: [0-9]+.
    std::string NumStr;

    if (LastChar == '.') { // Floatingpoint Number: .[0-9]+
      do {
        NumStr += LastChar;
        LastChar = getc(pFile);
        columnNo++;
      } while (isdigit(LastChar));

      if (NumStr.size() == 1)
        reportError(ErrKind::Lexical, returnTok(NumStr, INVALID),
                    "expected a digit after '.'");
      return returnTok(NumStr, FLOAT_LIT);
    } else {
      do { // Start of Number: [0-9]+
        NumStr += LastChar;
        LastChar = getc(pFile);
        columnNo++;
      } while (isdigit(LastChar));

      if (LastChar == '.') { // Floatingpoint Number: [0-9]+.[0-9]+)
        do {
          NumStr += LastChar;
          LastChar = getc(pFile);
          columnNo++;
        } while (isdigit(LastChar));

        // FloatVal = strtof(NumStr.c_str(), nullptr);
        return returnTok(NumStr, FLOAT_LIT);
      } else { // Integer : [0-9]+
        return returnTok(NumStr, INT_LIT);
      }
    }
  }

  if (LastChar == '&') {
    NextChar = getc(pFile);
    if (NextChar == '&') { // AND: &&
      LastChar = getc(pFile);
      columnNo += 2;
      return returnTok("&&", AND);
    } else {
      LastChar = NextChar;
      columnNo++;
      return returnTok("&", int('&'));
    }
  }

  if (LastChar == '|') {
    NextChar = getc(pFile);
    if (NextChar == '|') { // OR: ||
      LastChar = getc(pFile);
      columnNo += 2;
      return returnTok("||", OR);
    } else {
      LastChar = NextChar;
      columnNo++;
      return returnTok("|", int('|'));
    }
  }

  if (LastChar == '!') {
    NextChar = getc(pFile);
    if (NextChar == '=') { // NE: !=
      LastChar = getc(pFile);
      columnNo += 2;
      return returnTok("!=", NE);
    } else {
      LastChar = NextChar;
      columnNo++;
      return returnTok("!", NOT);
      ;
    }
  }

  if (LastChar == '<') {
    NextChar = getc(pFile);
    if (NextChar == '=') { // LE: <=
      LastChar = getc(pFile);
      columnNo += 2;
      return returnTok("<=", LE);
    } else {
      LastChar = NextChar;
      columnNo++;
      return returnTok("<", LT);
    }
  }

  if (LastChar == '>') {
    NextChar = getc(pFile);
    if (NextChar == '=') { // GE: >=
      LastChar = getc(pFile);
      columnNo += 2;
      return returnTok(">=", GE);
    } else {
      LastChar = NextChar;
      columnNo++;
      return returnTok(">", GT);
    }
  }

  if (LastChar == '/') { // could be division or could be the start of a comment
    LastChar = getc(pFile);
    columnNo++;
    if (LastChar == '/') { // definitely a comment
      do {
        LastChar = getc(pFile);
        columnNo++;
      } while (LastChar != EOF && LastChar != '\n' && LastChar != '\r');

      if (LastChar != EOF)
        return gettok();
    } else
      return returnTok("/", DIV);
  }

  if (LastChar == '+' || LastChar == '-' || LastChar == '*' ||
      LastChar == '%' || LastChar == LSQUARE || LastChar == RSQUARE) {
    int ThisChar = LastChar;
    LastChar = getc(pFile);
    columnNo++;
    return returnTok(std::string(1, ThisChar), ThisChar);
  }

  // Check for end of file.  Don't eat the EOF.
  if (LastChar == EOF) {
    columnNo++;
    return returnTok("0", EOF_TOK);
  }

  // Otherwise, just return the character as its ascii value.
  int ThisChar = LastChar;
  std::string s(1, ThisChar);
  LastChar = getc(pFile);
  columnNo++;
  TOKEN invalid = returnTok(s, INVALID);
  reportError(ErrKind::Lexical, invalid,
              "invalid character '" + s + "'");
}

//===----------------------------------------------------------------------===//
// Parser
//===----------------------------------------------------------------------===//

/// CurTok/getNextToken - Provide a simple token buffer.  CurTok is the current
/// token the parser is looking at.  getNextToken reads another token from the
/// lexer and updates CurTok with its results.
static TOKEN CurTok;
static std::deque<TOKEN> tok_buffer;

static TOKEN getNextToken() {

  if (tok_buffer.size() == 0)
    tok_buffer.push_back(gettok());

  TOKEN temp = tok_buffer.front();
  tok_buffer.pop_front();

  return CurTok = temp;
}

static void putBackToken(TOKEN tok) { tok_buffer.push_front(tok); }

class VariableASTnode;

/// ASTnode - Base class for all AST nodes.
class ASTnode {

public:
  SourceLocation Loc;
  void setLoc(const TOKEN &tok) { Loc = {tok.lineNo, tok.columnNo}; }
  virtual ~ASTnode() {}
  virtual VariableASTnode *asVariable() { return nullptr; }
  virtual Value *codegen() { return nullptr; };
  virtual std::string to_string() const { return ""; };
  virtual std::string to_tree_string(unsigned indent = 0) const {
    return std::string(indent, ' ') + to_string();
  }
};

/// IntASTnode - Class for integer literals like 1, 2, 10,
class IntASTnode : public ASTnode {
  int Val;
  TOKEN Tok;
  std::string Name;

public:
  IntASTnode(TOKEN tok, int val) : Val(val), Tok(tok) {}
  const std::string &getType() const { return Tok.lexeme; }
  std::string to_string() const override {
    return "IntLiteral(" + Tok.lexeme + ")";
  }
  std::string to_tree_string(unsigned indent = 0) const override {
    return std::string(indent, ' ') + "IntLiteral(" + Tok.lexeme + ")";
  }

  Value *codegen() override; 
};

/// BoolASTnode - Class for boolean literals true and false,
class BoolASTnode : public ASTnode {
  bool Bool;
  TOKEN Tok;

public:
  BoolASTnode(TOKEN tok, bool B) : Bool(B), Tok(tok) {}
  const std::string &getType() const { return Tok.lexeme; }
  std::string to_string() const override {
    return "BoolLiteral(" + Tok.lexeme + ")";
  }
  std::string to_tree_string(unsigned indent = 0) const override {
    return std::string(indent, ' ') + "BoolLiteral(" + Tok.lexeme + ")";
  }

  Value *codegen() override; 
};

/// FloatASTnode - Node class for floating point literals like "1.0".
class FloatASTnode : public ASTnode {
  float Val;
  TOKEN Tok;

public:
  FloatASTnode(TOKEN tok, float Val) : Val(Val), Tok(tok) {}
  const std::string &getType() const { return Tok.lexeme; }
  std::string to_string() const override {
    return "FloatLiteral(" + Tok.lexeme + ")";
  }
  std::string to_tree_string(unsigned indent = 0) const override {
    return std::string(indent, ' ') + "FloatLiteral(" + Tok.lexeme + ")";
  }

  Value *codegen() override; 
};

struct Storage {
  Value *Address;
  // A declared object's type, or the pointee type for an array parameter.
  Type *StoredType;
  bool IsArrayParameter = false;
};

/// A named variable, optionally followed by array subscripts.
enum IDENT_TYPE { IDENTIFIER = 0 };

class VariableASTnode : public ASTnode {
protected:
  TOKEN Tok;
  std::string Name;
  IDENT_TYPE VarType;
  std::vector<std::unique_ptr<ASTnode>> Indices;

public:
  VariableASTnode(TOKEN tok, const std::string &name,
                  std::vector<std::unique_ptr<ASTnode>> indices = {})
      : Tok(tok), Name(name), VarType(IDENT_TYPE::IDENTIFIER),
        Indices(std::move(indices)) {
    setLoc(tok);
  }
  Storage codegenAddress();
  Value *codegenArrayArgument(Type *expectedElementType);
  const std::string &getName() const { return Name; }
  const std::string &getType() const { return Tok.lexeme; }
  const IDENT_TYPE getVarType() const { return VarType; }
  VariableASTnode *asVariable() override { return this; }
  std::string to_string() const override {
    if (Indices.empty())
      return "Variable(" + Name + ")";
    std::string result = "ArrayAccess(" + Name;
    for (const auto &index : Indices)
      result += ", " + index->to_string();
    return result + ")";
  }
  std::string to_tree_string(unsigned indent = 0) const override {
    std::string padding(indent, ' ');
    if (Indices.empty())
      return padding + to_string();

    std::string result = padding + "ArrayAccess(" + Name;
    for (const auto &index : Indices)
      result += "\n" + padding + "  Index:\n" +
                index->to_tree_string(indent + 4);
    return result + "\n" + padding + ")";
  }

  Value *codegen() override; 
};

using Dimensions = std::vector<uint64_t>;

static std::string formatDimensions(const Dimensions &dimensions) {
  std::string result;
  for (uint64_t size : dimensions)
    result += "[" + std::to_string(size) + "]";
  return result;
}

/// ParamAST - Class for a parameter declaration
class ParamAST {
  std::string Name;
  std::string Type;
  Dimensions Sizes;

public:
  ParamAST(const std::string &name, const std::string &type,
           Dimensions sizes)
      : Name(name), Type(type), Sizes(std::move(sizes)) {}
  const std::string &getName() const { return Name; }
  const Dimensions &getDimensions() const { return Sizes; }
  const std::string &getType() const { return Type; }
  std::string to_string() const {
    return Type + " " + Name + formatDimensions(Sizes);
  }
};

/// DeclAST - Base class for declarations, variables and functions
class DeclAST : public ASTnode {

public:
  virtual ~DeclAST() {}
  virtual void declareCodegen() {}
  virtual void generateGlobalCodegen() {}
  virtual void generateFunctionCodegen() {}
};

/// VarDeclAST - Class for a variable declaration
class VarDeclAST : public DeclAST {
  std::unique_ptr<VariableASTnode> Var;
  std::string Type;
  Dimensions Sizes;

public:
  VarDeclAST(std::unique_ptr<VariableASTnode> var, const std::string &type,
             Dimensions sizes)
      : Var(std::move(var)), Type(type), Sizes(std::move(sizes)) {}
  const std::string &getType() const { return Type; }
  const std::string &getName() const { return Var->getName(); }
  std::string to_string() const override {
    return "LocalDecl(" + Type + " " + getName() +
           formatDimensions(Sizes) + ")";
  }

  Value *codegen() override; 
};

/// GlobVarDeclAST - Class for a Global variable declaration
class GlobVarDeclAST : public DeclAST {
  std::unique_ptr<VariableASTnode> Var;
  std::string Type;
  Dimensions Sizes;

public:
  GlobVarDeclAST(std::unique_ptr<VariableASTnode> var, const std::string &type,
                 Dimensions sizes)
      : Var(std::move(var)), Type(type), Sizes(std::move(sizes)) {}
  const std::string &getType() const { return Type; }
  const std::string &getName() const { return Var->getName(); }
  void generateGlobalCodegen() override { codegen(); }
  std::string to_string() const override {
    return "GlobalDecl(" + Type + " " + getName() +
           formatDimensions(Sizes) + ")";
  }

  Value *codegen() override; 
};

/// FunctionPrototypeAST - Class for a function declaration's signature
class FunctionPrototypeAST {
  std::string Name;
  std::string Type;
  std::vector<std::unique_ptr<ParamAST>> Params; // vector of parameters

public:
  FunctionPrototypeAST(const std::string &name, const std::string &type,
                       std::vector<std::unique_ptr<ParamAST>> params)
      : Name(name), Type(type), Params(std::move(params)) {}

  const std::string &getName() const { return Name; }
  const std::string &getType() const { return Type; }
  int getSize() const { return Params.size(); }
  std::vector<std::unique_ptr<ParamAST>> &getParams() { return Params; }
  const std::vector<std::unique_ptr<ParamAST>> &getParams() const {
    return Params;
  }
  std::string to_string() const {
    std::string result = Type + " " + Name + "(";
    for (size_t i = 0; i < Params.size(); ++i) {
      if (i != 0)
        result += ", ";
      result += Params[i]->to_string();
    }
    return result + ")";
  }
};

class ExprAST : public ASTnode {
  std::unique_ptr<ASTnode> Left;
  std::string Op;
  std::unique_ptr<ASTnode> Right;

public:
  ExprAST(std::unique_ptr<ASTnode> left, std::string op,
          std::unique_ptr<ASTnode> right)
      : Left(std::move(left)), Op(op), Right(std::move(right)) {}
  const ASTnode *getLeft() const { return Left.get(); }
  const ASTnode *getRight() const { return Right.get(); }
  const std::string &getOp() const { return Op; }
  std::string to_string() const override {
    return "Binary(" + Op + ", " + Left->to_string() + ", " +
           Right->to_string() + ")";
  }
  std::string to_tree_string(unsigned indent = 0) const override {
    std::string result = std::string(indent, ' ') + "Binary(" + Op + ")\n";
    result += Left->to_tree_string(indent + 2) + "\n";
    result += Right->to_tree_string(indent + 2);
    return result;
  }

  Value *codegen() override; 
};

/// BlockAST - Class for a block with declarations followed by statements
class BlockAST : public ASTnode {
  std::vector<std::unique_ptr<VarDeclAST>> LocalDecls; // vector of local decls
  std::vector<std::unique_ptr<ASTnode>> Stmts;         // vector of statements

  Value *codegenContents();

public:
  BlockAST(std::vector<std::unique_ptr<VarDeclAST>> localDecls,
           std::vector<std::unique_ptr<ASTnode>> stmts)
      : LocalDecls(std::move(localDecls)), Stmts(std::move(stmts)) {}
  std::string to_string() const override {
    std::string result = "Block(";
    bool first = true;
    for (const auto &decl : LocalDecls) {
      if (!first)
        result += ", ";
      result += decl->to_string();
      first = false;
    }
    for (size_t i = 0; i < Stmts.size(); ++i) {
      if (!first)
        result += ", ";
      result += Stmts[i]->to_string();
      first = false;
    }
    return result + ")";
  }
  std::string to_tree_string(unsigned indent = 0) const override {
    std::string result = std::string(indent, ' ') + "Block";
    bool hasChildren = !LocalDecls.empty() || !Stmts.empty();
    if (!hasChildren)
      return result + "()";
    result += "(\n";
    bool first = true;
    for (const auto &decl : LocalDecls) {
      if (!first)
        result += "\n";
      result += decl->to_tree_string(indent + 2);
      first = false;
    }
    for (const auto &stmt : Stmts) {
      if (!first)
        result += "\n";
      result += stmt->to_tree_string(indent + 2);
      first = false;
    }
    return result + "\n" + std::string(indent, ' ') + ")";
  }

  Value *codegen() override;
  Value *codegenInCurrentScope();
};

/// FunctionDeclAST - This class represents a function definition itself.
class FunctionDeclAST : public DeclAST {
  std::unique_ptr<FunctionPrototypeAST> Proto;
  std::unique_ptr<BlockAST> Block;

public:
  FunctionDeclAST(std::unique_ptr<FunctionPrototypeAST> Proto,
                  std::unique_ptr<BlockAST> Block)
      : Proto(std::move(Proto)), Block(std::move(Block)) {}
  const FunctionPrototypeAST *getPrototype() const { return Proto.get(); }
  std::string to_string() const override {
    return "Function(" + Proto->to_string() + ", " + Block->to_string() +
           ")";
  }
  std::string to_tree_string(unsigned indent = 0) const override {
    return std::string(indent, ' ') + "Function(\n" +
           std::string(indent + 2, ' ') + Proto->to_string() + "\n" +
           Block->to_tree_string(indent + 2) + "\n" +
           std::string(indent, ' ') + ")";
  }

  void declareCodegen() override;
  void generateFunctionCodegen() override { codegen(); }
  Value *codegen() override;
};

/// IfExprAST - Expression class for if/then/else.
class IfExprAST : public ASTnode {
  std::unique_ptr<ASTnode> Cond, Then, Else;

public:
  IfExprAST(std::unique_ptr<ASTnode> Cond, std::unique_ptr<ASTnode> Then,
            std::unique_ptr<ASTnode> Else)
      : Cond(std::move(Cond)), Then(std::move(Then)), Else(std::move(Else)) {}
  std::string to_string() const override {
    return "If(" + Cond->to_string() + ", " + Then->to_string() + ", " +
           (Else ? Else->to_string() : "none") + ")";
  }
  std::string to_tree_string(unsigned indent = 0) const override {
    std::string result = std::string(indent, ' ') + "If(\n" +
                         Cond->to_tree_string(indent + 2) + "\n" +
                         Then->to_tree_string(indent + 2);
    if (Else)
      result += "\n" + Else->to_tree_string(indent + 2);
    return result + "\n" + std::string(indent, ' ') + ")";
  }

  Value *codegen() override;
};

/// WhileExprAST - Expression class for while.
class WhileExprAST : public ASTnode {
  std::unique_ptr<ASTnode> Cond, Body;

public:
  WhileExprAST(std::unique_ptr<ASTnode> cond, std::unique_ptr<ASTnode> body)
      : Cond(std::move(cond)), Body(std::move(body)) {}
  std::string to_string() const override {
    return "While(" + Cond->to_string() + ", " + Body->to_string() + ")";
  }
  std::string to_tree_string(unsigned indent = 0) const override {
    return std::string(indent, ' ') + "While(\n" +
           Cond->to_tree_string(indent + 2) + "\n" +
           Body->to_tree_string(indent + 2) + "\n" +
           std::string(indent, ' ') + ")";
  }

  Value *codegen() override; 
};

/// ReturnAST - Class for a return value
class ReturnAST : public ASTnode {
  std::unique_ptr<ASTnode> Val;

public:
  ReturnAST(std::unique_ptr<ASTnode> value) : Val(std::move(value)) {}
  ASTnode *getValue() { return Val.get(); }
  std::string to_string() const override {
    return Val ? "Return(" + Val->to_string() + ")" : "Return()";
  }
  std::string to_tree_string(unsigned indent = 0) const override {
    if (!Val)
      return std::string(indent, ' ') + "Return()";
    return std::string(indent, ' ') + "Return(\n" +
           Val->to_tree_string(indent + 2) + "\n" +
           std::string(indent, ' ') + ")";
  }

  Value *codegen() override; 
};

/// ArgsAST - Class for a function argument in a function call
class ArgsAST : public ASTnode {
  std::string Callee;
  std::vector<std::unique_ptr<ASTnode>> ArgsList;

public:
  ArgsAST(const std::string &Callee, std::vector<std::unique_ptr<ASTnode>> list)
      : Callee(Callee), ArgsList(std::move(list)) {}
  const std::string &getCallee() const { return Callee; }
  const std::vector<std::unique_ptr<ASTnode>> &getArgs() const {
    return ArgsList; 
  } 
  std::string to_string() const override {
    std::string result = "Call(" + Callee;
    for (const auto &arg : ArgsList)
      result += ", " + arg->to_string();
    return result + ")";
  }
  std::string to_tree_string(unsigned indent = 0) const override {
    std::string result = std::string(indent, ' ') + "Call(" + Callee + ")";
    if (ArgsList.empty())
      return result;
    result += "\n";
    for (size_t i = 0; i < ArgsList.size(); ++i) {
      if (i != 0)
        result += "\n";
      result += ArgsList[i]->to_tree_string(indent + 2);
    }
    return result;
  }
  std::vector<std::unique_ptr<ASTnode>> &getArgs() {
    return ArgsList;
  }
  Value *codegen() override;
};

class UnaryExprAST : public ASTnode {
  char Operation;
  std::unique_ptr<ASTnode> Operand;

// UnaryAST - class for a unary operator and its operand, e.g. -x or !flag
public:
  UnaryExprAST(char op, std::unique_ptr<ASTnode> operand)
    : Operation(op), Operand(std::move(operand)) {}
    char getOperation() const { return Operation; }
    ASTnode *getOperand() { return Operand.get(); }
    const ASTnode *getOperand() const { return Operand.get(); }
    std::string to_string() const override {
      return "Unary(" + std::string(1, Operation) + ", " +
             Operand->to_string() + ")";
    }
    std::string to_tree_string(unsigned indent = 0) const override {
      return std::string(indent, ' ') + "Unary(" +
             std::string(1, Operation) + ")\n" +
             Operand->to_tree_string(indent + 2);
    }
  Value *codegen() override; 
};

// AssignmentAST - AST node for assigning the value of an expression to an
// identifier, such as "x = 3" or "x = y + 1"
class AssignmentAST : public ASTnode {
  std::unique_ptr<VariableASTnode> Target; 
  std::unique_ptr<ASTnode> AssignedValue;

public: 
  AssignmentAST(std::unique_ptr<VariableASTnode> target, 
                std::unique_ptr<ASTnode> value) 
      : Target(std::move(target)), AssignedValue(std::move(value)) {}

      const VariableASTnode *getTarget() const { return Target.get(); }
      const ASTnode *getValue() const { return AssignedValue.get(); }
      std::string to_string() const override {
        return "Assignment(" + Target->to_string() + ", " +
               AssignedValue->to_string() + ")";
      }

      VariableASTnode *getTarget() {
        return Target.get();
      }

      ASTnode *getValue() {
        return AssignedValue.get();
      }

      std::string to_tree_string(unsigned indent = 0) const override {
        return std::string(indent, ' ') + "Assignment(\n" +
               Target->to_tree_string(indent + 2) + "\n" +
               AssignedValue->to_tree_string(indent + 2) + "\n" +
               std::string(indent, ' ') + ")";
      }
  Value *codegen() override; 
};

class EmptyStmtAST : public ASTnode {
public:
  std::string to_string() const override { return "EmptyStmt"; }
  std::string to_tree_string(unsigned indent = 0) const override {
    return std::string(indent, ' ') + "EmptyStmt";
  }
  Value *codegen() override;
};

class ExternDeclAST : public DeclAST {
  std::unique_ptr<FunctionPrototypeAST> Proto;

public:
  explicit ExternDeclAST(std::unique_ptr<FunctionPrototypeAST> proto)
      : Proto(std::move(proto)) {}
  std::string to_string() const override {
    return "Extern(" + Proto->to_string() + ")";
  }
  std::string to_tree_string(unsigned indent = 0) const override {
    return std::string(indent, ' ') + "Extern(\n" +
           std::string(indent + 2, ' ') + Proto->to_string() + "\n" +
           std::string(indent, ' ') + ")";
  }
  const FunctionPrototypeAST *getPrototype() const {
    return Proto.get();
  }

  void declareCodegen() override;
  Value *codegen() override;
};

class ProgramAST : public ASTnode {
  std::vector<std::unique_ptr<DeclAST>> Decls;

public:
  void addDeclaration(std::unique_ptr<DeclAST> decl) {
    Decls.push_back(std::move(decl));
  }
  std::string to_string() const override {
    std::string result = "Program(";
    for (size_t i = 0; i < Decls.size(); ++i) {
      if (i != 0)
        result += ", ";
      result += Decls[i]->to_string();
    }
    return result + ")";
  }
  std::string to_tree_string(unsigned indent = 0) const override {
    std::string result = std::string(indent, ' ') + "Program";
    if (Decls.empty())
      return result + "()";
    result += "(\n";
    for (size_t i = 0; i < Decls.size(); ++i) {
      if (i != 0)
        result += "\n";
      result += Decls[i]->to_tree_string(indent + 2);
    }
    return result + "\n" + std::string(indent, ' ') + ")";
  }

  Value *codegen() override;
};

/// LogError* - These are little helper function for error handling.
static std::string foundText(const TOKEN &tok) {
  if (tok.type == EOF_TOK)
    return "end of file";
  return std::string("'") + tok.lexeme + "'";
}

std::unique_ptr<ASTnode> LogError(TOKEN tok, const char *Str) {
  reportError(ErrKind::Syntax, tok,
              std::string(Str) + ", found " + foundText(tok));
}

std::unique_ptr<FunctionPrototypeAST> LogErrorP(TOKEN tok, const char *Str) {
  reportError(ErrKind::Syntax, tok,
              std::string(Str) + ", found " + foundText(tok));
}

std::unique_ptr<ASTnode> LogError(const char *Str) {
  reportError(ErrKind::Syntax, CurTok,
              std::string(Str) + ", found " + foundText(CurTok));
}

//===----------------------------------------------------------------------===//
// Recursive Descent - Function call for each production
//===----------------------------------------------------------------------===//

static std::unique_ptr<ASTnode> ParseDecl();
static std::unique_ptr<ASTnode> ParseStmt();
static std::unique_ptr<BlockAST> ParseBlock();
static std::unique_ptr<ASTnode> ParseExper();
static std::unique_ptr<ParamAST> ParseParam();
static std::unique_ptr<VarDeclAST> ParseLocalDecl();
static std::vector<std::unique_ptr<ASTnode>> ParseStmtListPrime();

// element ::= FLOAT_LIT
static std::unique_ptr<ASTnode> ParseFloatNumberExpr() {
  auto Result = std::make_unique<FloatASTnode>(CurTok, CurTok.getFloatVal());
  getNextToken(); // consume the number
  return std::move(Result);
}

// element ::= INT_LIT
static std::unique_ptr<ASTnode> ParseIntNumberExpr() {
  uint64_t magnitude;
  if (StringRef(CurTok.lexeme).getAsInteger(10, magnitude) ||
      magnitude > INT32_MAX)
    reportError(ErrKind::Lexical, CurTok, "integer literal out of range for int");

  auto Result = std::make_unique<IntASTnode>(CurTok, static_cast<int32_t>(magnitude));
  getNextToken(); // consume the number
  return std::move(Result);
}

// element ::= BOOL_LIT
static std::unique_ptr<ASTnode> ParseBoolExpr() {
  auto Result = std::make_unique<BoolASTnode>(CurTok, CurTok.getBoolVal());
  getNextToken(); // consume the number
  return std::move(Result);
}

// param_list_prime ::= "," param param_list_prime
//                   |  ε
static std::vector<std::unique_ptr<ParamAST>> ParseParamListPrime() {
  std::vector<std::unique_ptr<ParamAST>> param_list;

  if (CurTok.type == COMMA) { // more parameters in list
    getNextToken();           // eat ","

    auto param = ParseParam();
    if (param) {
      param_list.push_back(std::move(param));
      auto param_list_prime = ParseParamListPrime();
      for (unsigned i = 0; i < param_list_prime.size(); i++) {
        param_list.push_back(std::move(param_list_prime.at(i)));
      }
    }
  } else if (CurTok.type == RPAR) { // FOLLOW(param_list_prime)
    // expand by param_list_prime ::= ε
    // do nothing
  } else {
    LogError(CurTok, "expected ',' or ')' in list of parameter declarations");
  }

  return param_list;
}

// dim_one, dim_two and dim_three allow up to three literal dimensions.
static Dimensions ParseDimensions() {
  Dimensions sizes;
  while (CurTok.type == LSQUARE) {
    if (sizes.size() == 3)
      LogError(CurTok, "arrays support at most three dimensions");
    getNextToken();
    if (CurTok.type != INT_LIT)
      LogError(CurTok, "expected integer literal for array dimension");

    uint64_t size;
    if (StringRef(CurTok.lexeme).getAsInteger(10, size) ||
        size == 0 || size > INT32_MAX)
      LogError(CurTok, "array dimension must be a positive int");
    sizes.push_back(size);

    getNextToken();
    if (CurTok.type != RSQUARE)
      LogError(CurTok, "expected ']' after array dimension");
    getNextToken();
  }
  return sizes;
}

// param ::= var_type IDENT dim_one
static std::unique_ptr<ParamAST> ParseParam() {

  std::string Type = CurTok.lexeme; // keep track of the type of the param
  getNextToken();                   // eat the type token

  if (CurTok.type != IDENT) {
    reportError(ErrKind::Syntax, CurTok,
                "expected identifier in parameter declaration");
  }

  std::string Name = CurTok.getIdentifierStr();
  getNextToken(); // eat "IDENT"
  return std::make_unique<ParamAST>(Name, Type, ParseDimensions());
}

// param_list ::= param param_list_prime
static std::vector<std::unique_ptr<ParamAST>> ParseParamList() {
  std::vector<std::unique_ptr<ParamAST>> param_list;

  auto param = ParseParam();
  if (param) {
    param_list.push_back(std::move(param));
    auto param_list_prime = ParseParamListPrime();
    for (unsigned i = 0; i < param_list_prime.size(); i++) {
      param_list.push_back(std::move(param_list_prime.at(i)));
    }
  }

  return param_list;
}

// params ::= param_list
//         |  ε
static std::vector<std::unique_ptr<ParamAST>> ParseParams() {
  std::vector<std::unique_ptr<ParamAST>> param_list;

  std::string Type;
  std::string Name = "";

  if (CurTok.type == INT_TOK || CurTok.type == FLOAT_TOK ||
      CurTok.type == BOOL_TOK) { // FIRST(param_list)

    auto list = ParseParamList();
    for (unsigned i = 0; i < list.size(); i++) {
      param_list.push_back(std::move(list.at(i)));
    }

  } else if (CurTok.type == VOID_TOK) { // FIRST("void")
    // void
    // check that the next token is a )
    getNextToken(); // eat 'void'
    if (CurTok.type != RPAR) {
      LogError(CurTok, "expected ')', after 'void' in \
       end of function declaration");
    }
  } else if (CurTok.type == RPAR) { // FOLLOW(params)
    // expand by params ::= ε
    // do nothing
  } else {
    LogError(
        CurTok,
        "expected 'int', 'bool' or 'float' in function declaration or ') in \
       end of function declaration");
  }

  return param_list;
}

static std::unique_ptr<ASTnode> ParseExper();
static std::vector<std::unique_ptr<ASTnode>> ParseArgs();
static std::vector<std::unique_ptr<ASTnode>> ParseArgList();

static bool isExpressionTerminator(int tokenType) {
  return tokenType == RPAR || tokenType == SC || tokenType == COMMA ||
         tokenType == RBRA || tokenType == RSQUARE || tokenType == ASSIGN ||
         tokenType == EOF_TOK;
}

// primary_expr ::= "(" expr ")"
//                | IDENT primary_tail
//                | INT_LIT
//                | FLOAT_LIT
//                | BOOL_LIT
static std::unique_ptr<ASTnode> ParsePrimaryExpr() {
    if (CurTok.type == LPAR) {
        getNextToken(); 

        auto expression = ParseExper(); 

        if (CurTok.type != RPAR) {
            LogError(CurTok, "expected ')' after expression");
        }
        getNextToken();

        return expression;
    }

    if (CurTok.type == IDENT) {
        // Parse an identifier and its tail (which could be a function call).
        TOKEN identifierToken = CurTok; 
        std::string name = CurTok.getIdentifierStr(); 

        getNextToken(); 

        if (CurTok.type == LPAR) {
          getNextToken();
          auto args = ParseArgs(); 

          if (CurTok.type != RPAR) 
            return LogError(CurTok, "expected ')' after function arguments"); 
          getNextToken(); 
          auto node = std::make_unique<ArgsAST>(name, std::move(args));
          node->setLoc(identifierToken);
          return node;
        }

        std::vector<std::unique_ptr<ASTnode>> indices;
        while (CurTok.type == LSQUARE) {
          if (indices.size() == 3)
            return LogError(CurTok, "array access supports at most three indices");
          getNextToken();
          indices.push_back(ParseExper());
          if (CurTok.type != RSQUARE)
            return LogError(CurTok, "expected ']' after array index");
          getNextToken();
        }
        return std::make_unique<VariableASTnode>(identifierToken, name,
                                                 std::move(indices));
    }
    if (CurTok.type == INT_LIT) {
        return ParseIntNumberExpr();
    }
    if (CurTok.type == FLOAT_LIT) {
        return ParseFloatNumberExpr(); 
    }
    if (CurTok.type == BOOL_LIT) {
        return ParseBoolExpr();
    }

    return LogError(CurTok, "expected a primary expression");
}

// unary_expr ::= "-" unary_expr
//              | "!" unary_expr
//              | primary_expr
static std::unique_ptr<ASTnode> ParseUnaryExpr() {
    if (CurTok.type == MINUS || CurTok.type == NOT) {
        TOKEN opToken = CurTok;
        char op = CurTok.type == MINUS ? '-' : '!';
        getNextToken(); 
        if (op == '-' && CurTok.type == INT_LIT) {
            uint64_t magnitude;
            // The signed minimum has no representable positive counterpart.
            if (!StringRef(CurTok.lexeme).getAsInteger(10, magnitude) &&
                magnitude == uint64_t{INT32_MAX} + 1) {
                TOKEN literal = CurTok;
                literal.lexeme.insert(0, "-");
                getNextToken();
                auto node = std::make_unique<IntASTnode>(literal, INT32_MIN);
                node->setLoc(opToken);
                return node;
            }
        }
        auto operand = ParseUnaryExpr(); 
        auto node = std::make_unique<UnaryExprAST>(op, std::move(operand));
        node->setLoc(opToken);
        return node;
    }
    return ParsePrimaryExpr();
}

// multiplicative_expr ::= unary_expr multiplicative_expr_tail

// multiplicative_expr_tail ::= "*" unary_expr multiplicative_expr_tail
//                            | "/" unary_expr multiplicative_expr_tail
//                            | "%" unary_expr multiplicative_expr_tail
//                            | epsilon
// Parse the first unary expression, then repeatedly parse "*", "/" or "%"
// followed by another unary expression. Stop when the lookahead is not one
// of those operators.
static std::unique_ptr<ASTnode> ParseMultiplicativeExpr() {
    auto left = ParseUnaryExpr();

    while (CurTok.type == ASTERIX || CurTok.type == DIV || CurTok.type == MOD) {
        TOKEN opToken = CurTok;
        std::string op =
            CurTok.type == ASTERIX ? "*" : (CurTok.type == DIV ? "/" : "%");
        getNextToken();
        auto right = ParseUnaryExpr();
        auto node = std::make_unique<ExprAST>(std::move(left), op, std::move(right));
        node->setLoc(opToken);
        left = std::move(node);
    }

    if (CurTok.type != PLUS && CurTok.type != MINUS &&
          CurTok.type != LE && CurTok.type != LT && CurTok.type != GE &&
          CurTok.type != GT && CurTok.type != EQ && CurTok.type != NE &&
          CurTok.type != AND && CurTok.type != OR &&
          !isExpressionTerminator(CurTok.type))
        return LogError(CurTok, "expected an operator or expression terminator");

    return left;
}

// additive_expr ::= multiplicative_expr additive_expr_tail

// additive_expr_tail ::= "+" multiplicative_expr additive_expr_tail
//                      | "-" multiplicative_expr additive_expr_tail
//                      | epsilon
// Parse the first multiplicative expression, then repeatedly parse "+" or "-"
// followed by another multiplicative expression. Stop when the lookahead is not one
// of those operators.
static std::unique_ptr<ASTnode> ParseAdditiveExpr() {
    auto left = ParseMultiplicativeExpr();

    while (CurTok.type == PLUS || CurTok.type == MINUS) {
        TOKEN opToken = CurTok;
        std::string op = CurTok.type == PLUS ? "+" : "-";
        getNextToken();
        auto right = ParseMultiplicativeExpr();
        auto node = std::make_unique<ExprAST>(std::move(left), op, std::move(right));
        node->setLoc(opToken);
        left = std::move(node);
    }

    if (CurTok.type != LE && CurTok.type != LT && CurTok.type != GE &&
          CurTok.type != GT && CurTok.type != EQ && CurTok.type != NE &&
          CurTok.type != AND && CurTok.type != OR &&
          !isExpressionTerminator(CurTok.type))
        return LogError(CurTok, "expected a relational operator or expression terminator");

    return left;
}

// relational_expr ::= additive_expr relational_expr_tail

// relational_expr_tail ::= "<=" additive_expr relational_expr_tail
//                        | "<" additive_expr relational_expr_tail
//                        | ">=" additive_expr relational_expr_tail
//                        | ">" additive_expr relational_expr_tail
//                        | epsilon
// Parse the first additive expression, then repeatedly parse "<=", "<", ">=", or ">"
// followed by another additive expression. Stop when the lookahead is not one
// of those operators.
static std::unique_ptr<ASTnode> ParseRelationalExpr() {
    auto left = ParseAdditiveExpr();

    while (CurTok.type == LE || CurTok.type == LT ||
           CurTok.type == GE || CurTok.type == GT) {
        TOKEN opToken = CurTok;
        std::string op = CurTok.lexeme;
        getNextToken();
        auto right = ParseAdditiveExpr();
        auto node = std::make_unique<ExprAST>(std::move(left), op, std::move(right));
        node->setLoc(opToken);
        left = std::move(node);
    }

    if (CurTok.type != EQ && CurTok.type != NE && CurTok.type != AND &&
          CurTok.type != OR && !isExpressionTerminator(CurTok.type))
        return LogError(CurTok, "expected an equality operator or expression terminator");

    return left;
}

// equality_expr ::= relational_expr equality_expr_tail

// equality_expr_tail ::= "==" relational_expr equality_expr_tail
//                      | "!=" relational_expr equality_expr_tail
//                      | epsilon
// Parse the first relational expression, then repeatedly parse "==", "!="
// followed by another relational expression. Stop when the lookahead is not one
// of those operators.
static std::unique_ptr<ASTnode> ParseEqualityExpr() {
    auto left = ParseRelationalExpr();

    while (CurTok.type == EQ || CurTok.type == NE) {
        TOKEN opToken = CurTok;
        std::string op = CurTok.lexeme;
        getNextToken();
        auto right = ParseRelationalExpr();
        auto node = std::make_unique<ExprAST>(std::move(left), op, std::move(right));
        node->setLoc(opToken);
        left = std::move(node);
    }

    if (CurTok.type != AND && CurTok.type != OR && !isExpressionTerminator(CurTok.type))
      return LogError(CurTok, "expected '&&', '||', or expression terminator");

    return left;
}

// and_expr ::= equality_expr and_expr_tail

// and_expr_tail ::= "&&" equality_expr and_expr_tail
//                 | epsilon
// Parse the first equality expression, then repeatedly parse "&&"
// followed by another equality expression. Stop when the lookahead is not one
// of those operators.
static std::unique_ptr<ASTnode> ParseAndExpr() {
    auto left = ParseEqualityExpr();

    while (CurTok.type == AND) {
        TOKEN opToken = CurTok;
        getNextToken();
        auto right = ParseEqualityExpr();
        auto node =
            std::make_unique<ExprAST>(std::move(left), "&&", std::move(right));
        node->setLoc(opToken);
        left = std::move(node);
    }

    if (CurTok.type != OR && !isExpressionTerminator(CurTok.type))
        return LogError(CurTok, "expected '||' or expression terminator");

    return left;
}

// or_expr ::= and_expr or_expr_tail
//
// or_expr_tail ::= "||" and_expr or_expr_tail
//                | epsilon
// Parse the first AND expression, then repeatedly parse "||" followed by
// another AND expression. Stop when the lookahead is not "||".
static std::unique_ptr<ASTnode> ParseOrExpr() {
    auto left = ParseAndExpr();

    while (CurTok.type == OR) {
        TOKEN opToken = CurTok;
        getNextToken();
        auto right = ParseAndExpr();
        auto node =
            std::make_unique<ExprAST>(std::move(left), "||", std::move(right));
        node->setLoc(opToken);
        left = std::move(node);
    }

    if (!isExpressionTerminator(CurTok.type))
        return LogError(CurTok, "expected an expression terminator");

    return left;
}

// assignment ::= or_expr assign_tail
// assign_tail ::= "=" assignment
//               | epsilon
static std::unique_ptr<ASTnode> ParseAssignment() {
    auto left = ParseOrExpr();

    if (CurTok.type != ASSIGN)
        return left;

    auto target = left->asVariable();
    if (target == nullptr)
        return LogError(CurTok, "invalid assignment target");

    TOKEN assignToken = CurTok;
    getNextToken();
    auto value = ParseAssignment();
    auto targetOwner = std::unique_ptr<VariableASTnode>(target);
    left.release();
    auto node =
        std::make_unique<AssignmentAST>(std::move(targetOwner), std::move(value));
    node->setLoc(assignToken);
    return node;
}

// expr ::= assignment
static std::unique_ptr<ASTnode> ParseExper() {
  return ParseAssignment();
}

static std::vector<std::unique_ptr<ASTnode>> ParseArgs() {
  if (CurTok.type == RPAR)
    return {};

  return ParseArgList();
}

static std::vector<std::unique_ptr<ASTnode>> ParseArgList() {
  std::vector<std::unique_ptr<ASTnode>> args;
  args.push_back(ParseExper());

  while (CurTok.type == COMMA) {
    getNextToken();
    args.push_back(ParseExper());
  }

  if (CurTok.type != RPAR) {
    LogError(CurTok, "expected ',' or ')' after function argument"); 
    return args; 
  }

  return args;
}

// expr_stmt ::= expr ";"
//            |  ";"
static std::unique_ptr<ASTnode> ParseExperStmt() {

  if (CurTok.type == SC) { // empty statement
    getNextToken();        // eat ;
    return std::make_unique<EmptyStmtAST>();
  } else {
    auto expr = ParseExper();
    if (expr) {
      if (CurTok.type == SC) {
        getNextToken(); // eat ;
        return expr;
      } else {
        LogError(CurTok, "expected ';' to end expression statement");
      }
    } else
      return nullptr;
  }
  return nullptr;
}

// else_stmt  ::= "else" block
//             |  ε
static std::unique_ptr<ASTnode> ParseElseStmt() {

  if (CurTok.type == ELSE) { // FIRST(else_stmt)
    // expand by else_stmt  ::= "else" "{" stmt "}"
    getNextToken(); // eat "else"

    if (!(CurTok.type == LBRA)) {
      return LogError(
          CurTok, "expected '{' to start else block of if-then-else statement");
    }
    auto Else = ParseBlock();
    if (!Else)
      return nullptr;
    return Else;
  } else if (CurTok.type == NOT || CurTok.type == MINUS ||
             CurTok.type == LPAR ||
             CurTok.type == IDENT || CurTok.type == INT_LIT ||
             CurTok.type == BOOL_LIT || CurTok.type == FLOAT_LIT ||
             CurTok.type == SC || CurTok.type == LBRA || CurTok.type == WHILE ||
             CurTok.type == IF ||
             CurTok.type == RETURN ||
             CurTok.type == RBRA) { // FOLLOW(else_stmt)
    // expand by else_stmt  ::= ε
    // return an empty statement
    return nullptr;
  } else
    LogError(CurTok, "expected 'else' or a valid statement-following token");

  return nullptr;
}

// if_stmt ::= "if" "(" expr ")" block else_stmt
static std::unique_ptr<ASTnode> ParseIfStmt() {
  TOKEN ifToken = CurTok;
  getNextToken(); // eat the if.
  if (CurTok.type == LPAR) {
    getNextToken(); // eat (
    // condition.
    auto Cond = ParseExper();
    if (!Cond)
      return nullptr;
    if (CurTok.type != RPAR)
      return LogError(CurTok, "expected )");
    getNextToken(); // eat )

    if (!(CurTok.type == LBRA)) {
      return LogError(CurTok, "expected '{' to start then block of if statement");
    }

    auto Then = ParseBlock();
    if (!Then)
      return nullptr;
    auto Else = ParseElseStmt();

    auto node = std::make_unique<IfExprAST>(std::move(Cond), std::move(Then),
                                            std::move(Else));
    node->setLoc(ifToken);
    return node;

  } else
    return LogError(CurTok, "expected (");

  return nullptr;
}

// return_stmt ::= "return" ";"
//             |  "return" expr ";"
static std::unique_ptr<ASTnode> ParseReturnStmt() {
  TOKEN returnToken = CurTok;
  getNextToken(); // eat the return
  if (CurTok.type == SC) {
    getNextToken(); // eat the ;
    // return a null value
    auto node = std::make_unique<ReturnAST>(std::move(nullptr));
    node->setLoc(returnToken);
    return node;
  } else if (CurTok.type == NOT || CurTok.type == MINUS ||
             CurTok.type == LPAR ||
             CurTok.type == IDENT || CurTok.type == BOOL_LIT ||
             CurTok.type == INT_LIT ||
             CurTok.type == FLOAT_LIT) { // FIRST(expr)
    auto val = ParseExper();
    if (!val)
      return nullptr;

    if (CurTok.type == SC) {
      getNextToken(); // eat the ;
      auto node = std::make_unique<ReturnAST>(std::move(val));
      node->setLoc(returnToken);
      return node;
    } else
      return LogError(CurTok, "expected ';'");
  } else
    return LogError(CurTok, "expected ';' or expression");

  return nullptr;
}

// while_stmt ::= "while" "(" expr ")" stmt
static std::unique_ptr<ASTnode> ParseWhileStmt() {
  TOKEN whileToken = CurTok;
  getNextToken(); // eat the while.
  if (CurTok.type == LPAR) {
    getNextToken(); // eat (
    // condition.
    auto Cond = ParseExper();
    if (!Cond)
      return nullptr;
    if (CurTok.type != RPAR)
      return LogError(CurTok, "expected )");
    getNextToken(); // eat )

    auto Body = ParseStmt();
    if (!Body)
      return nullptr;

    auto node = std::make_unique<WhileExprAST>(std::move(Cond),
                                               std::move(Body));
    node->setLoc(whileToken);
    return node;
  } else
    return LogError(CurTok, "expected (");
}

// stmt ::= expr_stmt
//      |  block
//      |  if_stmt
//      |  while_stmt
//      |  return_stmt
static std::unique_ptr<ASTnode> ParseStmt() {

  if (CurTok.type == NOT || CurTok.type == MINUS ||
      CurTok.type == LPAR || CurTok.type == IDENT || CurTok.type == BOOL_LIT ||
      CurTok.type == INT_LIT || CurTok.type == FLOAT_LIT ||
      CurTok.type == SC) { // FIRST(expr_stmt)
    // expand by stmt ::= expr_stmt
    auto expr_stmt = ParseExperStmt();
    return expr_stmt;
  } else if (CurTok.type == LBRA) { // FIRST(block)
    auto block_stmt = ParseBlock();
    if (block_stmt) {
      return block_stmt;
    }
  } else if (CurTok.type == IF) { // FIRST(if_stmt)
    auto if_stmt = ParseIfStmt();
    if (if_stmt) {
      return if_stmt;
    }
  } else if (CurTok.type == WHILE) { // FIRST(while_stmt)
    auto while_stmt = ParseWhileStmt();
    if (while_stmt) {
      return while_stmt;
    }
  } else if (CurTok.type == RETURN) { // FIRST(return_stmt)
    auto return_stmt = ParseReturnStmt();
    if (return_stmt) {
      return return_stmt;
    }
  }
  // else if(CurTok.type == RBRA) { // FOLLOW(stmt_list_prime)
  //  expand by stmt_list_prime ::= ε
  //  do nothing
  //}
  else { // syntax error
    return LogError(
        CurTok, "expected expression, block, if, while, return, or ';'");
  }
  return nullptr;
}

// stmt_list ::= stmt stmt_list_prime
static std::vector<std::unique_ptr<ASTnode>> ParseStmtList() {
  std::vector<std::unique_ptr<ASTnode>> stmt_list; // vector of statements
  if (CurTok.type == RBRA)
    return stmt_list;

  auto stmt = ParseStmt();
  if (stmt) {
    stmt_list.push_back(std::move(stmt));
  }
  auto stmt_list_prime = ParseStmtListPrime();
  for (unsigned i = 0; i < stmt_list_prime.size(); i++) {
    stmt_list.push_back(std::move(stmt_list_prime.at(i)));
  }
  return stmt_list;
}

// stmt_list_prime ::= stmt stmt_list_prime
//                  |  ε
static std::vector<std::unique_ptr<ASTnode>> ParseStmtListPrime() {
  std::vector<std::unique_ptr<ASTnode>> stmt_list; // vector of statements
  if (CurTok.type == NOT || CurTok.type == MINUS ||
      CurTok.type == LPAR || CurTok.type == IDENT || CurTok.type == BOOL_LIT ||
      CurTok.type == INT_LIT || CurTok.type == FLOAT_LIT || CurTok.type == SC ||
      CurTok.type == LBRA || CurTok.type == WHILE || CurTok.type == IF || 
      CurTok.type == RETURN) { // FIRST(stmt)
    // expand by stmt_list ::= stmt stmt_list_prime
    auto stmt = ParseStmt();
    if (stmt) {
      stmt_list.push_back(std::move(stmt));
    }
    auto stmt_prime = ParseStmtListPrime();
    for (auto &next_stmt : stmt_prime)
      stmt_list.push_back(std::move(next_stmt));
  } else if (CurTok.type == RBRA) { // FOLLOW(stmt_list_prime)
    // do nothing
  } else {
    LogError(CurTok, "expected a statement or '}' in statement list");
  }
  return stmt_list; // note stmt_list can be empty as we can have empty blocks,
                    // etc.
}

// local_decls_prime ::= local_decl local_decls_prime
//                    |  ε
static std::vector<std::unique_ptr<VarDeclAST>> ParseLocalDeclsPrime() {
  std::vector<std::unique_ptr<VarDeclAST>>
      local_decls_prime; // vector of local decls

  if (CurTok.type == INT_TOK || CurTok.type == FLOAT_TOK ||
      CurTok.type == BOOL_TOK) { // FIRST(local_decl)
    auto local_decl = ParseLocalDecl();
    if (local_decl) {
      local_decls_prime.push_back(std::move(local_decl));
    }
    auto prime = ParseLocalDeclsPrime();
    for (auto &decl : prime)
      local_decls_prime.push_back(std::move(decl));

  } else if (CurTok.type == MINUS || CurTok.type == NOT ||
             CurTok.type == LPAR || CurTok.type == IDENT ||
             CurTok.type == INT_LIT || CurTok.type == FLOAT_LIT ||
             CurTok.type == BOOL_LIT || CurTok.type == SC ||
             CurTok.type == LBRA || CurTok.type == IF || CurTok.type == WHILE ||
             CurTok.type == RETURN || CurTok.type == RBRA) {
    // do nothing;
  } else {
    LogError(
        CurTok,
        "expected local declaration, statement, or '}'\n");
  }

  return local_decls_prime;
}

// local_decl ::= var_type IDENT dim_one ";"
// var_type ::= "int"
//           |  "float"
//           |  "bool"
static std::unique_ptr<VarDeclAST> ParseLocalDecl() {
  TOKEN PrevTok;
  std::string Type;
  std::string Name = "";
  std::unique_ptr<VarDeclAST> local_decl;

  if (CurTok.type == INT_TOK || CurTok.type == FLOAT_TOK ||
      CurTok.type == BOOL_TOK) { // FIRST(var_type)
    PrevTok = CurTok;
    getNextToken(); // eat 'int' or 'float or 'bool'
    if (CurTok.type == IDENT) {
      Type = PrevTok.lexeme;
      Name = CurTok.getIdentifierStr(); // save the identifier name
      auto ident = std::make_unique<VariableASTnode>(CurTok, Name);
      TOKEN identifierToken = CurTok;
      getNextToken(); // eat 'IDENT'
      local_decl = std::make_unique<VarDeclAST>(std::move(ident), Type,
                                                ParseDimensions());
      local_decl->setLoc(identifierToken);
      if (CurTok.type != SC) {
        LogError(CurTok, "Expected ';' to end local variable declaration");
        return nullptr;
      }
      getNextToken(); // eat ';'
    } else {
      LogError(CurTok, "expected identifier' in local variable declaration");
      return nullptr;
    }
  }
  return local_decl;
}

// local_decls ::= local_decl local_decls_prime
static std::vector<std::unique_ptr<VarDeclAST>> ParseLocalDecls() {
  std::vector<std::unique_ptr<VarDeclAST>> local_decls; // vector of local decls

  if (CurTok.type == INT_TOK || CurTok.type == FLOAT_TOK ||
      CurTok.type == BOOL_TOK) { // FIRST(local_decl)

    auto local_decl = ParseLocalDecl();
    if (local_decl) 
      local_decls.push_back(std::move(local_decl));

    auto local_decls_prime = ParseLocalDeclsPrime();
    for (auto &decl : local_decls_prime)
      local_decls.push_back(std::move(decl));

  } else if (CurTok.type == MINUS || CurTok.type == NOT ||
             CurTok.type == LPAR || CurTok.type == IDENT ||
             CurTok.type == INT_LIT || CurTok.type == RETURN ||
             CurTok.type == FLOAT_LIT || CurTok.type == BOOL_LIT ||
             CurTok.type == COMMA || CurTok.type == LBRA || CurTok.type == IF ||
             CurTok.type == WHILE || CurTok.type == SC ||
             CurTok.type == RBRA) { 
                                     // do nothing
  } else {
    LogError(
        CurTok,
        "expected local declaration, statement, or '}'");
  }

  return local_decls;
}

// Parse a block.
// block ::= "{" local_decls stmt_list "}"
static std::unique_ptr<BlockAST> ParseBlock() {
  std::vector<std::unique_ptr<VarDeclAST>> local_decls; // vector of local decls
  std::vector<std::unique_ptr<ASTnode>> stmt_list;      // vector of statements

  getNextToken(); // eat '{'

  local_decls = ParseLocalDecls();
  stmt_list = ParseStmtList();
  if (CurTok.type == RBRA)
    getNextToken(); // eat '}'
  else {            // syntax error
    LogError(CurTok, "expected '}' , close body of block");
    return nullptr;
  }

  return std::make_unique<BlockAST>(std::move(local_decls),
                                    std::move(stmt_list));
}

// decl ::= var_decl
//       |  fun_decl
static std::unique_ptr<ASTnode> ParseDecl() {
  std::string IdName;
  std::vector<std::unique_ptr<ParamAST>> param_list;

  TOKEN PrevTok = CurTok; // to keep track of the type token

  if (CurTok.type == VOID_TOK || CurTok.type == INT_TOK ||
      CurTok.type == FLOAT_TOK || CurTok.type == BOOL_TOK) {
    getNextToken(); // eat the VOID_TOK, INT_TOK, BOOL_TOK or FLOAT_TOK

    if (CurTok.type == IDENT) {
      TOKEN identifierToken = CurTok;
      IdName = CurTok.getIdentifierStr(); // save the identifier name
      auto ident = std::make_unique<VariableASTnode>(CurTok, IdName);
      getNextToken(); // eat the IDENT
      if (CurTok.type == SC || CurTok.type == LSQUARE) {
        auto sizes = ParseDimensions();
        if (CurTok.type != SC)
          return LogError(CurTok, "expected ';' after global declaration");
        getNextToken();
        if (PrevTok.type != VOID_TOK) {
          auto node = std::make_unique<GlobVarDeclAST>(
              std::move(ident), PrevTok.lexeme, std::move(sizes));
          node->setLoc(identifierToken);
          return node;
        } else
          reportError(ErrKind::Type, PrevTok,
                      "cannot declare variable with type 'void'");
      } else if (CurTok.type ==
                 LPAR) { // found '(' then this is a function declaration.
        getNextToken();  // eat (

        auto P =
            ParseParams(); // parse the parameters, returns a vector of params
        // if (P.size() == 0) return nullptr;
        if (CurTok.type != RPAR) // syntax error
          return LogError(CurTok, "expected ')' in function declaration");

        getNextToken();          // eat )
        if (CurTok.type != LBRA) // syntax error
          return LogError(
              CurTok, "expected '{' in function declaration, function body");

        auto B = ParseBlock(); // parse the function body
        if (!B)
          return nullptr;

        // now create a Function prototype
        // create a Function body
        // put these to together
        // and return a std::unique_ptr<FunctionDeclAST>
        auto Proto = std::make_unique<FunctionPrototypeAST>(
            IdName, PrevTok.lexeme, std::move(P));
        auto node = std::make_unique<FunctionDeclAST>(std::move(Proto),
                                                      std::move(B));
        node->setLoc(identifierToken);
        return node;
      } else
        return LogError(CurTok, "expected ';' or '('");
    } else
      return LogError(CurTok, "expected an identifier");

  } else
    LogError(CurTok,
             "expected 'void', 'int', 'float', 'bool', or EOF token");

  return nullptr;
}

// extern ::= "extern" type_spec IDENT "(" params ")" ";"
static std::unique_ptr<FunctionPrototypeAST> ParseExtern() {
  std::string IdName;
  TOKEN PrevTok;

  if (CurTok.type == EXTERN) {
    getNextToken(); // eat the EXTERN

    if (CurTok.type == VOID_TOK || CurTok.type == INT_TOK ||
        CurTok.type == FLOAT_TOK || CurTok.type == BOOL_TOK) {

      PrevTok = CurTok; // to keep track of the type token
      getNextToken();   // eat the VOID_TOK, INT_TOK, BOOL_TOK or FLOAT_TOK
      
      if (CurTok.type != IDENT) 
          return LogErrorP(CurTok, "expected identifier in extern declaration");

      IdName = CurTok.getIdentifierStr(); // save the identifier name
      auto ident = std::make_unique<VariableASTnode>(CurTok, IdName);
      getNextToken(); // eat the IDENT
      
      if (CurTok.type != LPAR) 
          return LogErrorP(CurTok, "expected '(' in extern function declaration");
      getNextToken();

      auto params = ParseParams();
      if (CurTok.type != RPAR) // syntax error
        return LogErrorP(CurTok, "expected ')' in closing extern function declaration");

      getNextToken();
      
      if (CurTok.type != SC)
        return LogErrorP(
            CurTok, "expected ';' after extern declaration");

      getNextToken();

      auto prototype = std::make_unique<FunctionPrototypeAST>(
          IdName, PrevTok.lexeme, std::move(params));
      return prototype;
    }

  } 

  return LogErrorP(CurTok, "expected 'void', 'int', 'float', or 'bool' after 'extern'");

  return nullptr;
}

// program ::= extern_list decl_list
static std::unique_ptr<ProgramAST> parser() {
  auto program = std::make_unique<ProgramAST>();

  if (CurTok.type == EOF_TOK) {
    LogError(CurTok, "expected at least one declaration");
  }

  while (CurTok.type == EXTERN) {
    TOKEN externToken = CurTok;
    auto prototype = ParseExtern();
    if (prototype) {
      auto node = std::make_unique<ExternDeclAST>(std::move(prototype));
      node->setLoc(externToken);
      program->addDeclaration(std::move(node));
    }
  }

  if (CurTok.type == EOF_TOK) {
    LogError(CurTok, "expected a declaration after extern declarations");
  }

  while (CurTok.type == VOID_TOK || CurTok.type == INT_TOK ||
         CurTok.type == FLOAT_TOK || CurTok.type == BOOL_TOK) {
    auto declaration = ParseDecl();
    if (declaration) {
      auto *decl = static_cast<DeclAST *>(declaration.release());
      program->addDeclaration(std::unique_ptr<DeclAST>(decl));
    }
  }

  if (CurTok.type != EOF_TOK) {
    LogError(CurTok, "unexpected token after program declarations");
  }

  return program;
}

//===----------------------------------------------------------------------===//
// Code Generation
//===----------------------------------------------------------------------===//

static LLVMContext TheContext;
static IRBuilder<> Builder(TheContext);
static std::unique_ptr<Module> TheModule;

// Symbol table for all functions
static std::map<std::string, Function*> NamedFunctions;
// The pointee type of each array parameter, or null for a scalar parameter.
static std::map<Function *, std::vector<Type *>> ArrayParameterTypes;

// Global variables 
static std::map<std::string, Storage> GlobalNamedValues;

// Local variables - one map per active scope
static std::vector<std::map<std::string, Storage>> LocalScopes;
static BasicBlock *CurrentFunctionEntry = nullptr;

// Useful codegen helper methods. 

[[noreturn]] static void CodegenError(const std::string &message) {
  reportError(ErrKind::Type, SourceLocation{}, message);
}

[[noreturn]] static void CodegenError(ErrKind kind, SourceLocation location,
                                      const std::string &message) {
  reportError(kind, location, message);
}

static Type *getLLVMType(const std::string &type) {
  if (type == "int")
    return Type::getInt32Ty(TheContext);

  if (type == "float")
    return Type::getFloatTy(TheContext);

  if (type == "bool")
    return Type::getInt1Ty(TheContext);

  if (type == "void")
    return Type::getVoidTy(TheContext);

  CodegenError("unknown MiniC type '" + type + "'");
}

static Type *getObjectType(const std::string &type, const Dimensions &sizes,
                           bool arrayParameter = false) {
  Type *objectType = getLLVMType(type);
  // An array parameter points to an element of its outermost dimension.
  size_t firstDimension = arrayParameter ? 1 : 0;
  for (size_t i = sizes.size(); i > firstDimension; --i)
    objectType = ArrayType::get(objectType, sizes[i - 1]);
  return objectType;
}

static Function *declareFunction(const FunctionPrototypeAST &prototype,
                                 SourceLocation location) {
  const std::string &name = prototype.getName();
  std::vector<Type *> parameterTypes;

  std::vector<Type *> arrayParameterTypes;
  for (const auto &param : prototype.getParams()) {
    bool isArray = !param->getDimensions().empty();
    parameterTypes.push_back(isArray ? PointerType::getUnqual(TheContext)
                                     : getLLVMType(param->getType()));
    arrayParameterTypes.push_back(
        isArray ? getObjectType(param->getType(), param->getDimensions(), true)
                : nullptr);
  }

  FunctionType *functionType =
      FunctionType::get(getLLVMType(prototype.getType()),
                        parameterTypes, false);

  auto existing = NamedFunctions.find(name);
  if (existing != NamedFunctions.end()) {
    if (existing->second->getFunctionType() != functionType ||
        ArrayParameterTypes.at(existing->second) != arrayParameterTypes)
      CodegenError(ErrKind::Type, location,
                   "conflicting declarations for function '" + name + "'");

    return existing->second;
  }

  Function *function = Function::Create(
      functionType,
      Function::ExternalLinkage,
      name,
      TheModule.get());

  NamedFunctions[name] = function;
  ArrayParameterTypes.emplace(function, std::move(arrayParameterTypes));
  return function;
}

static const Storage *lookupLocal(const std::string &name) {
  for (auto scope = LocalScopes.rbegin(); scope != LocalScopes.rend(); ++scope) {
    auto it = scope->find(name); 
    if (it != scope->end())
      return &it->second;
  }
  return nullptr; 
}

static bool currentBlockHasTerminator() {
  BasicBlock *block = Builder.GetInsertBlock();
  return block && !block->empty() && block->back().isTerminator();
}

static int wideningRank(Type *t) {
  if (t->isIntegerTy(1))  return 0;
  if (t->isIntegerTy(32)) return 1;
  if (t->isFloatTy())     return 2;
  return -1;
}

static Value *widenTo(Value *value, Type *targetType,
                      const std::string &context, SourceLocation location) {
  Type *sourceType = value->getType();
  if (sourceType == targetType)
    return value;

  int sourceRank = wideningRank(sourceType);
  int targetRank = wideningRank(targetType);

  bool unsupportedType = sourceRank < 0 || targetRank < 0;
  bool isNarrowing     = sourceRank > targetRank;
  if (unsupportedType || isNarrowing)
    CodegenError(ErrKind::Type, location,
                 "cannot convert value in " + context +
                     " (narrowing or invalid)");

  const int BOOL_RANK = 0, INT_RANK = 1;

  if (targetRank == INT_RANK)
    return Builder.CreateZExt(value, targetType);     // bool -> int
  if (sourceRank == BOOL_RANK)
    return Builder.CreateUIToFP(value, targetType);   // bool -> float
  return Builder.CreateSIToFP(value, targetType);     // int  -> float
}

static Value *codegenCondition(Value *value, SourceLocation location) {
  if (!value)
    CodegenError(ErrKind::Type, location, "failed to generate condition");

  if (value->getType()->isIntegerTy(1))
    return value;

  if (value->getType()->isIntegerTy(32)) {
    return Builder.CreateICmpNE(
        value,
        ConstantInt::get(Type::getInt32Ty(TheContext), 0),
        "condition");
  }

  if (value->getType()->isFloatTy()) {
    return Builder.CreateFCmpUNE(
        value,
        ConstantFP::get(Type::getFloatTy(TheContext), 0.0),
        "condition");
  }

  CodegenError(ErrKind::Type, location,
               "condition must be bool, int, or float");
}

// AST codegen methods. 

Value *IntASTnode::codegen() {
  return ConstantInt::get(
    getLLVMType("int"),
    Val, 
    true
  );
}

Value *FloatASTnode::codegen() {
  return ConstantFP::get(
    getLLVMType("float"),
    Val
  );
}

Value *BoolASTnode::codegen() {
  return ConstantInt::get(getLLVMType("bool"), Bool ? 1 : 0);
}

Storage VariableASTnode::codegenAddress() {
  const Storage *storage = lookupLocal(Name);
  if (!storage) {
    auto global = GlobalNamedValues.find(Name);
    if (global == GlobalNamedValues.end())
      CodegenError(ErrKind::Scope, Loc,
                   "use of undeclared variable '" + Name + "'");
    storage = &global->second;
  }
  if (Indices.empty())
    return *storage;

  std::vector<Value *> indices;
  if (!storage->IsArrayParameter)
    indices.push_back(Builder.getInt32(0));

  Type *elementType = storage->StoredType;
  for (size_t i = 0; i < Indices.size(); ++i) {
    if (i != 0 || !storage->IsArrayParameter) {
      auto *array = dyn_cast<ArrayType>(elementType);
      if (!array)
        CodegenError(ErrKind::Type, Loc, "too many indices for '" + Name + "'");
      elementType = array->getElementType();
    }

    Value *index = Indices[i]->codegen();
    if (!index || !index->getType()->isIntegerTy(32))
      CodegenError(ErrKind::Type, Loc, "array index must have type int");
    indices.push_back(index);
  }

  Value *address = Builder.CreateGEP(storage->StoredType, storage->Address,
                                     indices, Name + ".element");
  return {address, elementType};
}

Value *VariableASTnode::codegen() {
  Storage storage = codegenAddress();
  if (storage.IsArrayParameter || storage.StoredType->isArrayTy())
    CodegenError(ErrKind::Type, Loc,
                 "array '" + Name + "' requires an index for each dimension");
  return Builder.CreateLoad(storage.StoredType, storage.Address, Name + ".value");
}

Value *VariableASTnode::codegenArrayArgument(Type *expectedElementType) {
  Storage storage = codegenAddress();
  auto *arrayType = dyn_cast<ArrayType>(storage.StoredType);
  Type *elementType = storage.IsArrayParameter
                          ? storage.StoredType
                          : (arrayType ? arrayType->getElementType() : nullptr);
  if (elementType != expectedElementType)
    CodegenError(ErrKind::Type, Loc,
                 "incompatible array element type or shape for '" + Name + "'");

  if (storage.IsArrayParameter)
    return storage.Address;

  Value *indices[] = {Builder.getInt32(0), Builder.getInt32(0)};
  return Builder.CreateGEP(arrayType, storage.Address, indices, Name + ".data");
}

Value *VarDeclAST::codegen() {
  if (LocalScopes.empty())
    CodegenError("local declaration outside a function scope"); 
  
    auto &currentScope = LocalScopes.back(); 

    if (currentScope.find(getName()) != currentScope.end())
      CodegenError(ErrKind::Scope, Loc,
                   "identifier '" + getName() +
                       "' is already declared in this scope");

    if (!CurrentFunctionEntry)
      CodegenError("local declaration outside a function body");

    IRBuilder<> entryBuilder(CurrentFunctionEntry);
    entryBuilder.SetInsertPoint(CurrentFunctionEntry,
                                CurrentFunctionEntry->begin());
    llvm::Type *objectType = getObjectType(Type, Sizes);
    AllocaInst *allocation =
        entryBuilder.CreateAlloca(objectType, nullptr, getName());
    if (objectType->isArrayTy())
      Builder.CreateStore(Constant::getNullValue(objectType), allocation);

    currentScope[getName()] = {allocation, objectType};

    return allocation;
}

Value *GlobVarDeclAST::codegen() {
  if (GlobalNamedValues.find(getName()) != GlobalNamedValues.end())
    CodegenError(ErrKind::Scope, Loc,
                 "identifier '" + getName() +
                     "' is already declared in this scope");

  llvm::Type *llvmType = getObjectType(Type, Sizes);

  auto *global = new GlobalVariable(
    *TheModule, 
    llvmType, 
    false, 
    GlobalValue::ExternalLinkage, 
    Constant::getNullValue(llvmType), 
    getName()
  ); 

  GlobalNamedValues[getName()] = {global, llvmType};

  return global;
}

Value *ExprAST::codegen() {
  Value *left = Left->codegen();
  if (!left)
    CodegenError("failed to generate left operand");

  if (Op == "&&" || Op == "||") {
    BasicBlock *leftBlock = Builder.GetInsertBlock();
    if (!leftBlock)
      CodegenError("logical expression outside a function");

    Function *function = leftBlock->getParent();
    BasicBlock *rightBlock =
        BasicBlock::Create(TheContext, "logic.rhs", function);
    BasicBlock *mergeBlock =
        BasicBlock::Create(TheContext, "logic.end", function);
    Value *leftCondition = codegenCondition(left, Loc);

    if (Op == "&&")
      Builder.CreateCondBr(leftCondition, rightBlock, mergeBlock);
    else
      Builder.CreateCondBr(leftCondition, mergeBlock, rightBlock);

    Builder.SetInsertPoint(rightBlock);
    Value *right = Right->codegen();
    if (!right)
      CodegenError("failed to generate right operand");
    Value *rightCondition = codegenCondition(right, Loc);
    BasicBlock *rightEnd = Builder.GetInsertBlock();
    if (currentBlockHasTerminator())
      CodegenError("logical operand cannot terminate a block");
    Builder.CreateBr(mergeBlock);

    Builder.SetInsertPoint(mergeBlock);
    PHINode *result = Builder.CreatePHI(Type::getInt1Ty(TheContext), 2,
                                        "logical");
    if (Op == "&&") {
      result->addIncoming(ConstantInt::getFalse(TheContext), leftBlock);
      result->addIncoming(rightCondition, rightEnd);
    } else {
      result->addIncoming(ConstantInt::getTrue(TheContext), leftBlock);
      result->addIncoming(rightCondition, rightEnd);
    }
    return result;
  }

  Value *right = Right->codegen();
  if (!right)
    CodegenError("failed to generate right operand");

  int leftRank = wideningRank(left->getType());
  int rightRank = wideningRank(right->getType());
  if (leftRank < 0 || rightRank < 0)
    CodegenError(ErrKind::Type, Loc,
                 "binary operands must be bools, integers, or floats");

  int commonRank = std::max({leftRank, rightRank, 1});
  Type *commonType = commonRank == 0
                         ? getLLVMType("bool")
                         : (commonRank == 1 ? getLLVMType("int")
                                            : getLLVMType("float"));
  left = widenTo(left, commonType, "binary expression", Loc);
  right = widenTo(right, commonType, "binary expression", Loc);

  const bool useFloat = commonRank == 2;

  if (Op == "+" || Op == "-" || Op == "*" || Op == "/" || Op == "%") {
    if (Op == "%" && useFloat)
      CodegenError(ErrKind::Type, Loc,
                   "operator '%' requires integer operands");

    if (useFloat) {
      if (Op == "+")
        return Builder.CreateFAdd(left, right, "faddtmp");
      if (Op == "-")
        return Builder.CreateFSub(left, right, "fsubtmp");
      if (Op == "*")
        return Builder.CreateFMul(left, right, "fmultmp");
      return Builder.CreateFDiv(left, right, "fdivtmp");
    }

    if (Op == "+")
      return Builder.CreateAdd(left, right, "addtmp");
    if (Op == "-")
      return Builder.CreateSub(left, right, "subtmp");
    if (Op == "*")
      return Builder.CreateMul(left, right, "multmp");
    if (Op == "/")
      return Builder.CreateSDiv(left, right, "divtmp");
    return Builder.CreateSRem(left, right, "modtmp");
  }

  ICmpInst::Predicate intPredicate;
  FCmpInst::Predicate floatPredicate;
  if (Op == "==") {
    intPredicate = ICmpInst::ICMP_EQ;
    floatPredicate = FCmpInst::FCMP_OEQ;
  } else if (Op == "!=") {
    intPredicate = ICmpInst::ICMP_NE;
    floatPredicate = FCmpInst::FCMP_UNE;
  } else if (Op == "<") {
    intPredicate = ICmpInst::ICMP_SLT;
    floatPredicate = FCmpInst::FCMP_OLT;
  } else if (Op == "<=") {
    intPredicate = ICmpInst::ICMP_SLE;
    floatPredicate = FCmpInst::FCMP_OLE;
  } else if (Op == ">") {
    intPredicate = ICmpInst::ICMP_SGT;
    floatPredicate = FCmpInst::FCMP_OGT;
  } else if (Op == ">=") {
    intPredicate = ICmpInst::ICMP_SGE;
    floatPredicate = FCmpInst::FCMP_OGE;
  } else {
    CodegenError("unknown binary operator '" + Op + "'");
  }

  if (useFloat)
    return Builder.CreateFCmp(floatPredicate, left, right, "cmptmp");
  return Builder.CreateICmp(intPredicate, left, right, "cmptmp");
}

Value *BlockAST::codegenContents() {
  Value *lastValue = nullptr; 

  for (auto &declaration : LocalDecls) {
    declaration->codegen();
  }

  for (auto &statement : Stmts) {
    if (currentBlockHasTerminator())
      break;
    lastValue = statement->codegen();
  }

  return lastValue;
}

Value *BlockAST::codegen() {
  LocalScopes.push_back({});
  Value *lastValue = codegenContents();
  LocalScopes.pop_back();
  return lastValue;
}

Value *BlockAST::codegenInCurrentScope() {
  return codegenContents();
}

Value *FunctionDeclAST::codegen() {
  Function *function = NamedFunctions.at(Proto->getName());

  if (!function->empty())
    CodegenError(ErrKind::Scope, Loc,
                 "duplicate function definition '" + Proto->getName() + "'");

  BasicBlock *entry = BasicBlock::Create(TheContext, "entry", function);
  Builder.SetInsertPoint(entry);
  CurrentFunctionEntry = entry;

  LocalScopes.emplace_back();

  unsigned index = 0;
  for (Argument &argument : function->args()) {
    const auto &parameter = Proto->getParams().at(index);
    Type *elementType = ArrayParameterTypes.at(function).at(index++);
    if (LocalScopes.back().find(parameter->getName()) !=
        LocalScopes.back().end())
      CodegenError(ErrKind::Scope, Loc,
                   "identifier '" + parameter->getName() +
                       "' is already declared in this scope");

    if (elementType) {
      LocalScopes.back()[parameter->getName()] = {&argument, elementType, true};
    } else {
      AllocaInst *allocation = Builder.CreateAlloca(
          argument.getType(), nullptr, parameter->getName());
      Builder.CreateStore(&argument, allocation);
      LocalScopes.back()[parameter->getName()] = {allocation, argument.getType()};
    }
  }

  Block->codegenInCurrentScope();

  if (!currentBlockHasTerminator()) {
    Type *returnType = function->getReturnType();
    if (returnType->isVoidTy()) {
      Builder.CreateRetVoid();
    } else if (Proto->getName() == "main" && returnType->isIntegerTy(32)) {
      Builder.CreateRet(Builder.getInt32(0));
    } else {
      CodegenError(ErrKind::Type, Loc,
                   "control may reach end of non-void function '" +
                       Proto->getName() + "' without returning a value");
    }
  }

  LocalScopes.pop_back();
  CurrentFunctionEntry = nullptr;
  return function;
}

Value *IfExprAST::codegen() {
  BasicBlock *currentBlock = Builder.GetInsertBlock();
  if (!currentBlock)
    CodegenError("if statement outside a function");

  Function *function = currentBlock->getParent();
  BasicBlock *thenBlock = BasicBlock::Create(TheContext, "if.then", function);
  BasicBlock *elseBlock = BasicBlock::Create(TheContext, "if.else", function);
  BasicBlock *mergeBlock = BasicBlock::Create(TheContext, "if.end", function);

  Value *conditionValue = Cond->codegen();
  if (!conditionValue)
    CodegenError(ErrKind::Type, Loc, "failed to generate if condition");
  Value *condition = codegenCondition(conditionValue, Loc);
  Builder.CreateCondBr(condition, thenBlock, elseBlock);

  Builder.SetInsertPoint(thenBlock);
  Then->codegen();
  bool thenTerminated = currentBlockHasTerminator();
  if (!thenTerminated)
    Builder.CreateBr(mergeBlock);

  Builder.SetInsertPoint(elseBlock);
  if (Else)
    Else->codegen();
  BasicBlock *elseEndBlock = Builder.GetInsertBlock();
  bool elseTerminated = currentBlockHasTerminator();
  if (!elseTerminated)
    Builder.CreateBr(mergeBlock);

  Builder.SetInsertPoint(mergeBlock);
  auto *constant = dyn_cast<ConstantInt>(condition);
  if ((thenTerminated && elseTerminated) ||
      (constant && (constant->isOne() ? thenTerminated : elseTerminated)))
    Builder.CreateUnreachable();

  return nullptr;
}

Value *WhileExprAST::codegen() {
  BasicBlock *currentBlock = Builder.GetInsertBlock();
  if (!currentBlock)
    CodegenError("while statement outside a function");

  Function *function = currentBlock->getParent();
  BasicBlock *conditionBlock =
      BasicBlock::Create(TheContext, "while.cond", function);
  BasicBlock *bodyBlock =
      BasicBlock::Create(TheContext, "while.body", function);
  BasicBlock *exitBlock =
      BasicBlock::Create(TheContext, "while.exit", function);

  Builder.CreateBr(conditionBlock);

  Builder.SetInsertPoint(conditionBlock);
  Value *conditionValue = Cond->codegen();
  if (!conditionValue)
    CodegenError(ErrKind::Type, Loc, "failed to generate while condition");
  Value *condition = codegenCondition(conditionValue, Loc);
  bool infinite = false;
  if (auto *constant = dyn_cast<ConstantInt>(condition))
    infinite = constant->isOne();
  Builder.CreateCondBr(condition, bodyBlock, exitBlock);

  Builder.SetInsertPoint(bodyBlock);
  Body->codegen();
  if (!currentBlockHasTerminator())
    Builder.CreateBr(conditionBlock);

  Builder.SetInsertPoint(exitBlock);
  if (infinite)
    Builder.CreateUnreachable();
  return nullptr;
}

Value *ReturnAST::codegen() {
  BasicBlock *block = Builder.GetInsertBlock(); 

  if (!block) 
    CodegenError("return outside a function"); 

  Function *function = block->getParent();
  Type *returnType = function->getReturnType(); 

  if (!getValue()) {
    if (!returnType->isVoidTy())
      CodegenError(ErrKind::Type, Loc,
                   "non-void function must return a value");
    
    return Builder.CreateRetVoid(); 
  }

  if (returnType->isVoidTy()) 
    CodegenError(ErrKind::Type, Loc,
                 "void function cannot return a value");
  
  Value *value = getValue()->codegen(); 
  if (!value)
    CodegenError(ErrKind::Type, Loc, "failed to generate return value");

  value = widenTo(value, returnType,
                  "return from function '" + function->getName().str() + "'",
                  Loc);

  return Builder.CreateRet(value);
}

Value *ArgsAST::codegen() {
  if (lookupLocal(Callee) ||
      GlobalNamedValues.find(Callee) != GlobalNamedValues.end())
    CodegenError(ErrKind::Type, Loc,
                 "cannot call variable '" + Callee + "'");

  auto functionIt = NamedFunctions.find(Callee);

  if (functionIt == NamedFunctions.end())
    CodegenError(ErrKind::Scope, Loc,
                 "use of undeclared function '" + Callee + "'");

  Function *function = functionIt->second;
  FunctionType *functionType = function->getFunctionType();

  if (functionType->getNumParams() != ArgsList.size()) {
    CodegenError(ErrKind::Arity, Loc,
                 "'" + Callee + "' expects " +
                     std::to_string(functionType->getNumParams()) +
                     " arguments, got " + std::to_string(ArgsList.size()));
  }

  std::vector<Value *> arguments;

  const auto &arrayParameterTypes = ArrayParameterTypes.at(function);
  for (size_t i = 0; i < ArgsList.size(); ++i) {
    if (Type *elementType = arrayParameterTypes[i]) {
      auto *variable = ArgsList[i]->asVariable();
      if (!variable)
        CodegenError(ErrKind::Type, Loc,
                     "expected array argument to '" + Callee + "'");
      arguments.push_back(variable->codegenArrayArgument(elementType));
      continue;
    }

    Value *argument = ArgsList[i]->codegen();

    if (!argument)
      CodegenError(ErrKind::Type, Loc, "failed to generate function argument");

    Type *expectedType = functionType->getParamType(i);

    arguments.push_back(widenTo(argument, expectedType,
                                "argument to '" + Callee + "'", Loc));
  }

  if (functionType->getReturnType()->isVoidTy()) {
    return Builder.CreateCall(function, arguments);
  }

  return Builder.CreateCall(function, arguments, "calltmp");
}

Value *UnaryExprAST::codegen() {
  Value *value = getOperand()->codegen(); 

  if (!value) 
    CodegenError("failed to generate the unary operand");

  if (getOperation() == '-') {
    if (value->getType()->isIntegerTy()) {
      value = widenTo(value, Type::getInt32Ty(TheContext), "unary '-'", Loc);
      return Builder.CreateNeg(value, "negtmp");
    }
    
    if (value->getType()->isFloatTy())
      return Builder.CreateFNeg(value, "fnegtmp");

    CodegenError(ErrKind::Type, Loc,
                 "unary '-' requires an integer or a float");
  }

  if (getOperation() == '!') {
    if (value->getType()->isIntegerTy(1)) {
      return Builder.CreateICmpEQ(
        value, 
        ConstantInt::get(Type::getInt1Ty(TheContext), 0), 
        "nottmp");
    }

    if (value->getType()->isIntegerTy(32)) {
      return Builder.CreateICmpEQ(
        value, 
        ConstantInt::get(Type::getInt32Ty(TheContext), 0), 
        "nottmp");
    }

    if (value->getType()->isFloatTy()) {
      return Builder.CreateFCmpOEQ(
        value, 
        ConstantFP::get(Type::getFloatTy(TheContext), 0.0), 
        "nottmp");
    }

    CodegenError(ErrKind::Type, Loc,
                 "logical '!' requires a scalar value");
  }

  CodegenError("unknown unary operator");
}

Value *AssignmentAST::codegen() {
  const std::string &name = getTarget()->getName();

  Storage target = getTarget()->codegenAddress();
  if (target.IsArrayParameter || target.StoredType->isArrayTy())
    CodegenError(ErrKind::Type, Loc,
                 "assignment to array '" + name + "' requires a scalar element");

  Value *value = getValue()->codegen();

  if (!value) 
    CodegenError(ErrKind::Type, Loc, "failed to generate assignment value");

  value = widenTo(value, target.StoredType, "assignment to '" + name + "'", Loc);

  Builder.CreateStore(value, target.Address);

  return value;

}

Value *EmptyStmtAST::codegen() {
  return nullptr;
}

void FunctionDeclAST::declareCodegen() {
  declareFunction(*getPrototype(), Loc);
}

void ExternDeclAST::declareCodegen() {
  declareFunction(*getPrototype(), Loc);
}

Value *ExternDeclAST::codegen() {
  return declareFunction(*getPrototype(), Loc);
}

Value *ProgramAST::codegen() {
  // Register every function signature before generating any function body.
  for (auto &declaration : Decls)
    declaration->declareCodegen();

  // Globals must exist before function bodies can load or store them.
  for (auto &declaration : Decls)
    declaration->generateGlobalCodegen();

  // Generate function bodies only after functions and globals are available.
  for (auto &declaration : Decls)
    declaration->generateFunctionCodegen();

  return nullptr;
}
//===----------------------------------------------------------------------===//
// AST Printer
//===----------------------------------------------------------------------===//

// void IntASTnode::display(int tabs) {
//   printf("%s\n",getType().c_str());
// }

//===----------------------------------------------------------------------===//
// Main driver code.
//===----------------------------------------------------------------------===//

int main(int argc, char **argv) {
  if (argc == 2) {
    InputFileName = argv[1];
    pFile = fopen(argv[1], "r");
    if (pFile == NULL) {
      perror("Error opening file");
      return 1;
    }
  } else {
    std::cout << "Usage: ./code InputFile\n";
    return 1;
  }

  std::remove("output.ll");

  // initialize line number and column numbers to zero
  lineNo = 1;
  columnNo = 1;

  // Get the first token and parse from there.
  getNextToken();

  // Make the module, which holds all the code.
  TheModule = std::make_unique<Module>("mini-c", TheContext);

  auto program = parser();
  printf("********************* AST (begin) *******************************\n");
  printf("%s\n", program->to_tree_string().c_str());
  printf("********************* AST (end) *********************************\n");

  program->codegen();

  auto Filename = "output.ll";
  if (verifyModule(*TheModule, &errs())) {
    std::remove(Filename);
    fprintf(stderr, "LLVM module verification failed\n");
    fclose(pFile);
    return 2;
  }

  fprintf(stderr, "Compilation succeeded\n");
  printf(
      "********************* FINAL IR (begin) ****************************\n");
  // Print out all of the generated code into a file called output.ll
  // printf("%s\n", argv[1]);
  std::error_code EC;
  raw_fd_ostream dest(Filename, EC, sys::fs::OF_None);

  if (EC) {
    errs() << "Could not open file: " << EC.message();
    return 1;
  }
  // TheModule->print(errs(), nullptr); // print IR to terminal
  TheModule->print(dest, nullptr);
  printf(
      "********************* FINAL IR (end) ******************************\n");

  fclose(pFile); // close the file that contains the code that was parsed
  return 0;
}
