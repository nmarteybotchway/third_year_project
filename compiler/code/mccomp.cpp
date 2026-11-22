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
#include <set>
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
class SemanticContext;

enum class ScalarType { Void, Bool, Int, Float };

using Dimensions = std::vector<uint64_t>;

struct MiniCType {
  ScalarType Scalar;
  Dimensions Shape;

  bool operator==(const MiniCType &other) const {
    return Scalar == other.Scalar && Shape == other.Shape;
  }
  bool isArray() const { return !Shape.empty(); }
  bool isNumeric() const { return !isArray() && Scalar != ScalarType::Void; }
};


/// ASTnode - Base class for all AST nodes.
class ASTnode {

public:
  SourceLocation Loc;
  void setLoc(const TOKEN &tok) { Loc = {tok.lineNo, tok.columnNo}; }
  virtual ~ASTnode() {}
  virtual VariableASTnode *asVariable() { return nullptr; }
  virtual MiniCType check(SemanticContext &context) = 0;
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

  // An integer literal has type int.
  MiniCType check(SemanticContext &) override { return {ScalarType::Int, {}}; }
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

  // A boolean literal has type bool.
  MiniCType check(SemanticContext &) override { return {ScalarType::Bool, {}}; }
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

  // A floating literal has type float.
  MiniCType check(SemanticContext &) override { return {ScalarType::Float, {}}; }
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
  Value *codegenArrayArgument();
  MiniCType checkAddress(SemanticContext &context);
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

  MiniCType check(SemanticContext &context) override;
  Value *codegen() override; 
};

// Format array extents for declaration labels in the AST.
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
  SourceLocation Loc;

public:
  ParamAST(const std::string &name, const std::string &type,
           Dimensions sizes, SourceLocation location)
      : Name(name), Type(type), Sizes(std::move(sizes)), Loc(location) {}
  SourceLocation getLocation() const { return Loc; }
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

  MiniCType check(SemanticContext &context) override;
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

  MiniCType check(SemanticContext &context) override;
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
  ScalarType OperandType = ScalarType::Void;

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

  MiniCType check(SemanticContext &context) override;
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

  MiniCType check(SemanticContext &context) override;
  Value *codegen() override;
  Value *codegenInCurrentScope();
  void checkInCurrentScope(SemanticContext &context);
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
  MiniCType check(SemanticContext &context) override;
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

  MiniCType check(SemanticContext &context) override;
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

  MiniCType check(SemanticContext &context) override;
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

  MiniCType check(SemanticContext &context) override;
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
  MiniCType check(SemanticContext &context) override;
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
  MiniCType check(SemanticContext &context) override;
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
  MiniCType check(SemanticContext &context) override;
  Value *codegen() override; 
};

class EmptyStmtAST : public ASTnode {
public:
  std::string to_string() const override { return "EmptyStmt"; }
  std::string to_tree_string(unsigned indent = 0) const override {
    return std::string(indent, ' ') + "EmptyStmt";
  }
  // An empty statement has no value to type-check.
  MiniCType check(SemanticContext &) override { return {ScalarType::Void, {}}; }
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
  MiniCType check(SemanticContext &context) override;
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

  MiniCType check(SemanticContext &context) override;
  Value *codegen() override;
};

/// LogError* - These are little helper function for error handling.
// Format the current token for a syntax diagnostic.
static std::string foundText(const TOKEN &tok) {
  if (tok.type == EOF_TOK)
    return "end of file";
  return std::string("'") + tok.lexeme + "'";
}

// Report a syntax error at the supplied token.
std::unique_ptr<ASTnode> LogError(TOKEN tok, const char *Str) {
  reportError(ErrKind::Syntax, tok,
              std::string(Str) + ", found " + foundText(tok));
}

// Report a syntax error while parsing a function prototype.
std::unique_ptr<FunctionPrototypeAST> LogErrorP(TOKEN tok, const char *Str) {
  reportError(ErrKind::Syntax, tok,
              std::string(Str) + ", found " + foundText(tok));
}

// Report a syntax error at the current token.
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
// Parse a float literal into an AST node.
static std::unique_ptr<ASTnode> ParseFloatNumberExpr() {
  auto Result = std::make_unique<FloatASTnode>(CurTok, CurTok.getFloatVal());
  getNextToken(); // consume the number
  return std::move(Result);
}

// element ::= INT_LIT
// Parse a decimal integer literal and check its range.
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
// Parse a true or false literal into an AST node.
static std::unique_ptr<ASTnode> ParseBoolExpr() {
  auto Result = std::make_unique<BoolASTnode>(CurTok, CurTok.getBoolVal());
  getNextToken(); // consume the number
  return std::move(Result);
}

// param_list_tail ::= "," param param_list_tail
//                   |  ε
// Parse the remaining parameters after the first one.
static std::vector<std::unique_ptr<ParamAST>> ParseParamListPrime() {
  std::vector<std::unique_ptr<ParamAST>> param_list;

  if (CurTok.type == COMMA) { // more parameters in list
    getNextToken();

    auto param = ParseParam();
    if (param) {
      param_list.push_back(std::move(param));
      auto param_list_prime = ParseParamListPrime();
      for (unsigned i = 0; i < param_list_prime.size(); i++) {
        param_list.push_back(std::move(param_list_prime.at(i)));
      }
    }
  } else if (CurTok.type == RPAR) { // FOLLOW(param_list_tail)
    // expand by param_list_tail ::= ε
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
// Parse one parameter, including any fixed array dimensions.
static std::unique_ptr<ParamAST> ParseParam() {

  std::string Type = CurTok.lexeme; // keep track of the type of the param
  getNextToken();

  if (CurTok.type != IDENT) {
    reportError(ErrKind::Syntax, CurTok,
                "expected identifier in parameter declaration");
  }

  TOKEN name = CurTok;
  getNextToken();
  return std::make_unique<ParamAST>(
      name.getIdentifierStr(), Type, ParseDimensions(),
      SourceLocation{name.lineNo, name.columnNo});
}

// param_list ::= param param_list_tail
// Parse a non-empty parameter list.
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
// Parse the parameter list, including the two zero-parameter forms.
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
    getNextToken();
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

// Identify tokens that hand control back to the enclosing parser.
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
// Parse a literal, grouped expression, variable, array access, or call.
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
// Parse a prefix operator and its operand, or a primary expression.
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
// Parse an assignment or an expression at higher precedence.
static std::unique_ptr<ASTnode> ParseAssignment() {
    const bool startsWithIdentifier = CurTok.type == IDENT;
    auto left = ParseOrExpr();

    if (CurTok.type != ASSIGN)
        return left;

    auto target = left->asVariable();
    // Grouping preserves the inner AST, but a target must start with its name.
    if (!startsWithIdentifier || target == nullptr)
        return LogError(CurTok, "invalid assignment target");

    TOKEN assignToken = CurTok;
    getNextToken();
    // Recurse on the RHS so a = b = c groups as a = (b = c).
    auto value = ParseAssignment();
    auto targetOwner = std::unique_ptr<VariableASTnode>(target);
    left.release();
    auto node =
        std::make_unique<AssignmentAST>(std::move(targetOwner), std::move(value));
    node->setLoc(assignToken);
    return node;
}

// expr ::= assignment
// Parse an expression starting at the lowest precedence.
static std::unique_ptr<ASTnode> ParseExper() {
  return ParseAssignment();
}

// Parse a possibly empty list of call arguments.
static std::vector<std::unique_ptr<ASTnode>> ParseArgs() {
  if (CurTok.type == RPAR)
    return {};

  return ParseArgList();
}

// Parse comma-separated expressions up to the closing parenthesis.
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
// Parse an expression statement or a standalone semicolon.
static std::unique_ptr<ASTnode> ParseExperStmt() {

  if (CurTok.type == SC) { // empty statement
    getNextToken();
    return std::make_unique<EmptyStmtAST>();
  } else {
    auto expr = ParseExper();
    if (expr) {
      if (CurTok.type == SC) {
        getNextToken();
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
// Parse the optional else block.
static std::unique_ptr<ASTnode> ParseElseStmt() {

  if (CurTok.type == ELSE) { // FIRST(else_stmt)
    // else_stmt ::= "else" block
    getNextToken();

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
// Parse an if condition and its braced branches.
static std::unique_ptr<ASTnode> ParseIfStmt() {
  TOKEN ifToken = CurTok;
  getNextToken();
  if (CurTok.type == LPAR) {
    getNextToken();
    // condition.
    auto Cond = ParseExper();
    if (!Cond)
      return nullptr;
    if (CurTok.type != RPAR)
      return LogError(CurTok, "expected )");
    getNextToken();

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
// Parse a return statement with or without a value.
static std::unique_ptr<ASTnode> ParseReturnStmt() {
  TOKEN returnToken = CurTok;
  getNextToken();
  if (CurTok.type == SC) {
    getNextToken();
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
      getNextToken();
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
// Parse a while condition and its body statement.
static std::unique_ptr<ASTnode> ParseWhileStmt() {
  TOKEN whileToken = CurTok;
  getNextToken();
  if (CurTok.type == LPAR) {
    getNextToken();
    // condition.
    auto Cond = ParseExper();
    if (!Cond)
      return nullptr;
    if (CurTok.type != RPAR)
      return LogError(CurTok, "expected )");
    getNextToken();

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
// Select a statement parser from the current token.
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
  else { // syntax error
    return LogError(
        CurTok, "expected expression, block, if, while, return, or ';'");
  }
  return nullptr;
}

// stmt_list ::= stmt stmt_list_tail | ε
// Parse the statements in a block, which may be empty.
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

// stmt_list_tail ::= stmt stmt_list_tail
//                  |  ε
// Parse the remaining statements up to the closing brace.
static std::vector<std::unique_ptr<ASTnode>> ParseStmtListPrime() {
  std::vector<std::unique_ptr<ASTnode>> stmt_list; // vector of statements
  if (CurTok.type == NOT || CurTok.type == MINUS ||
      CurTok.type == LPAR || CurTok.type == IDENT || CurTok.type == BOOL_LIT ||
      CurTok.type == INT_LIT || CurTok.type == FLOAT_LIT || CurTok.type == SC ||
      CurTok.type == LBRA || CurTok.type == WHILE || CurTok.type == IF || 
      CurTok.type == RETURN) { // FIRST(stmt)
    // Expand stmt_list_tail with another statement.
    auto stmt = ParseStmt();
    if (stmt) {
      stmt_list.push_back(std::move(stmt));
    }
    auto stmt_prime = ParseStmtListPrime();
    for (auto &next_stmt : stmt_prime)
      stmt_list.push_back(std::move(next_stmt));
  } else if (CurTok.type == RBRA) { // FOLLOW(stmt_list_tail)
    // do nothing
  } else {
    LogError(CurTok, "expected a statement or '}' in statement list");
  }
  return stmt_list;
}

// local_decls_tail ::= local_decl local_decls_tail
//                    |  ε
// Parse the remaining declarations at the start of a block.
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
// Parse a local scalar or array declaration.
static std::unique_ptr<VarDeclAST> ParseLocalDecl() {
  TOKEN PrevTok;
  std::string Type;
  std::string Name = "";
  std::unique_ptr<VarDeclAST> local_decl;

  if (CurTok.type == INT_TOK || CurTok.type == FLOAT_TOK ||
      CurTok.type == BOOL_TOK) { // FIRST(var_type)
    PrevTok = CurTok;
    getNextToken();
    if (CurTok.type == IDENT) {
      Type = PrevTok.lexeme;
      Name = CurTok.getIdentifierStr(); // save the identifier name
      auto ident = std::make_unique<VariableASTnode>(CurTok, Name);
      TOKEN identifierToken = CurTok;
      getNextToken();
      local_decl = std::make_unique<VarDeclAST>(std::move(ident), Type,
                                                ParseDimensions());
      local_decl->setLoc(identifierToken);
      if (CurTok.type != SC) {
        LogError(CurTok, "Expected ';' to end local variable declaration");
        return nullptr;
      }
      getNextToken();
    } else {
      LogError(CurTok, "expected identifier' in local variable declaration");
      return nullptr;
    }
  }
  return local_decl;
}

// local_decls ::= local_decl local_decls_tail | ε
// Parse the optional local declaration list before the statements.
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

// block ::= "{" local_decls stmt_list "}"
// Parse a braced block with declarations followed by statements.
static std::unique_ptr<BlockAST> ParseBlock() {
  std::vector<std::unique_ptr<VarDeclAST>> local_decls; // vector of local decls
  std::vector<std::unique_ptr<ASTnode>> stmt_list;      // vector of statements

  getNextToken();

  local_decls = ParseLocalDecls();
  stmt_list = ParseStmtList();
  if (CurTok.type == RBRA)
    getNextToken();
  else {            // syntax error
    LogError(CurTok, "expected '}' , close body of block");
    return nullptr;
  }

  return std::make_unique<BlockAST>(std::move(local_decls),
                                    std::move(stmt_list));
}

// decl ::= var_decl
//       |  fun_decl
// Parse a global variable declaration or a function definition.
static std::unique_ptr<ASTnode> ParseDecl() {
  std::string IdName;
  std::vector<std::unique_ptr<ParamAST>> param_list;

  TOKEN PrevTok = CurTok; // to keep track of the type token

  if (CurTok.type == VOID_TOK || CurTok.type == INT_TOK ||
      CurTok.type == FLOAT_TOK || CurTok.type == BOOL_TOK) {
    getNextToken();

    if (CurTok.type == IDENT) {
      TOKEN identifierToken = CurTok;
      IdName = CurTok.getIdentifierStr(); // save the identifier name
      auto ident = std::make_unique<VariableASTnode>(CurTok, IdName);
      getNextToken();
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
        getNextToken();

        auto P =
            ParseParams(); // parse the parameters, returns a vector of params

        if (CurTok.type != RPAR) // syntax error
          return LogError(CurTok, "expected ')' in function declaration");

        getNextToken();
        if (CurTok.type != LBRA) // syntax error
          return LogError(
              CurTok, "expected '{' in function declaration, function body");

        auto B = ParseBlock(); // parse the function body
        if (!B)
          return nullptr;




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
// Parse a function prototype introduced by extern.
static std::unique_ptr<FunctionPrototypeAST> ParseExtern() {
  std::string IdName;
  TOKEN PrevTok;

  if (CurTok.type == EXTERN) {
    getNextToken();

    if (CurTok.type == VOID_TOK || CurTok.type == INT_TOK ||
        CurTok.type == FLOAT_TOK || CurTok.type == BOOL_TOK) {

      PrevTok = CurTok; // to keep track of the type token
      getNextToken();
      
      if (CurTok.type != IDENT) 
          return LogErrorP(CurTok, "expected identifier in extern declaration");

      IdName = CurTok.getIdentifierStr(); // save the identifier name
      auto ident = std::make_unique<VariableASTnode>(CurTok, IdName);
      getNextToken();
      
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
// Parse a complete MiniC translation unit through end of file.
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
// Semantic analysis
//===----------------------------------------------------------------------===//

// Decode a type name from the parsed declaration.
static ScalarType scalarType(StringRef name) {
  if (name == "bool")
    return ScalarType::Bool;
  if (name == "int")
    return ScalarType::Int;
  if (name == "float")
    return ScalarType::Float;
  assert(name == "void");
  return ScalarType::Void;
}

// Build a declared type and validate array elements and size.
static MiniCType objectType(StringRef name, const Dimensions &shape,
                            SourceLocation loc, bool arrayParameter = false) {
  MiniCType type{scalarType(name), shape};
  if (!type.isArray())
    return type;
  if (type.Scalar != ScalarType::Int && type.Scalar != ScalarType::Float)
    reportError(ErrKind::Type, loc,
                "array elements must have type int or float");

  // The coursework targets x86-64, with signed 64-bit address offsets.
  // LLVM's data layout also needs to represent the allocation size in bits.
  constexpr uint64_t maxObjectBytes =
      std::min(uint64_t{INT64_MAX}, uint64_t{UINT64_MAX} / 8);
  uint64_t bytes = 4; // Both MiniC array element types occupy four bytes.
  // An array parameter lowers to a pointer to its inner element.
  for (size_t i = arrayParameter ? 1 : 0; i < shape.size(); ++i) {
    if (bytes > maxObjectBytes / shape[i])
      reportError(ErrKind::Type, loc, arrayParameter
                                         ? "array parameter stride is too large"
                                         : "array object is too large");
    bytes *= shape[i];
  }
  return type;
}

// Require a valid implicit conversion to the destination type.
static void requireWidening(MiniCType source, MiniCType target,
                            const std::string &description,
                            SourceLocation loc) {
  // ScalarType is ordered so numeric conversions follow bool -> int -> float.
  if (!source.isNumeric() || !target.isNumeric() ||
      source.Scalar > target.Scalar)
    reportError(ErrKind::Type, loc,
                "cannot convert value in " + description +
                    " (narrowing or invalid)");
}

// Require a scalar value that can be tested for truth.
static void requireCondition(MiniCType type, SourceLocation loc) {
  if (!type.isNumeric())
    reportError(ErrKind::Type, loc, "condition must be bool, int, or float");
}

// Array parameters ignore the outer extent. The remaining shape determines
// stride.
static bool compatibleParameter(const MiniCType &left, const MiniCType &right) {
  if (!left.isArray() || !right.isArray())
    return left == right;
  return left.Scalar == right.Scalar &&
         std::equal(left.Shape.begin() + 1, left.Shape.end(),
                    right.Shape.begin() + 1, right.Shape.end());
}

struct SemanticSymbol {
  // Type is the object's type or the function's return type.
  MiniCType Type;
  bool IsFunction = false;
  bool Defined = false;
  std::vector<MiniCType> Parameters;
};

class SemanticContext {
  using Scope = std::map<std::string, SemanticSymbol>;
  // The first scope is the shared file-scope namespace.
  std::vector<Scope> Scopes{1};

public:
  ScalarType ReturnType = ScalarType::Void;

  // Start a nested lexical scope.
  void enterScope() { Scopes.emplace_back(); }
  // Restore the enclosing scope.
  void leaveScope() { Scopes.pop_back(); }

  // Register a variable or parameter in the current scope.
  void declareObject(const std::string &name, MiniCType type,
                     SourceLocation loc) {
    // Inserting only into the current scope allows shadowing in nested blocks.
    if (!Scopes.back().emplace(name, SemanticSymbol{std::move(type)}).second)
      reportError(ErrKind::Scope, loc,
                  "identifier '" + name +
                      "' is already declared in this scope");
  }

  // Resolve a name from the innermost scope outward.
  const SemanticSymbol *lookup(const std::string &name) const {
    // The nearest declaration wins for both variable references and calls.
    for (auto scope = Scopes.rbegin(); scope != Scopes.rend(); ++scope) {
      auto symbol = scope->find(name);
      if (symbol != scope->end())
        return &symbol->second;
    }
    return nullptr;
  }

  // Register a function signature or check it against an earlier declaration.
  void declareFunction(const FunctionPrototypeAST &prototype, bool definition,
                       SourceLocation loc) {
    SemanticSymbol signature{
        {scalarType(prototype.getType()), {}}, true, definition, {}};
    // Parameter names must be unique even for an extern with no body scope.
    std::set<std::string> parameterNames;
    for (const auto &param : prototype.getParams()) {
      auto type = objectType(param->getType(), param->getDimensions(),
                             param->getLocation(), /*arrayParameter=*/true);
      if (!parameterNames.insert(param->getName()).second)
        reportError(ErrKind::Scope, param->getLocation(),
                    "duplicate parameter '" + param->getName() + "'");
      signature.Parameters.push_back(std::move(type));
    }

    const auto &name = prototype.getName();
    auto [entry, inserted] = Scopes.front().try_emplace(name, signature);
    if (inserted)
      return;

    auto &previous = entry->second;
    // A compatible prototype and definition share one symbol and one body.
    if (!previous.IsFunction)
      reportError(ErrKind::Scope, loc,
                  "function '" + name + "' conflicts with a variable");
    if (!(previous.Type == signature.Type) ||
        !std::equal(previous.Parameters.begin(), previous.Parameters.end(),
                    signature.Parameters.begin(), signature.Parameters.end(),
                    compatibleParameter))
      reportError(ErrKind::Type, loc,
                  "conflicting declarations for function '" + name + "'");
    if (definition && previous.Defined)
      reportError(ErrKind::Scope, loc,
                  "duplicate function definition '" + name + "'");

    previous.Defined |= definition;
  }
};

// Check declarations in source order so each use sees only declarations already
// in scope. A function registers its own signature before checking its body.
MiniCType ProgramAST::check(SemanticContext &context) {
  for (const auto &decl : Decls)
    decl->check(context);
  return {ScalarType::Void, {}};
}

// Validate and register an external function prototype.
MiniCType ExternDeclAST::check(SemanticContext &context) {
  context.declareFunction(*Proto, false, Loc);
  return {ScalarType::Void, {}};
}

// Register the signature, then check the body with parameters in scope.
MiniCType FunctionDeclAST::check(SemanticContext &context) {
  context.declareFunction(*Proto, true, Loc);
  context.ReturnType = scalarType(Proto->getType());
  // Parameters and the function body's outer declarations share a scope.
  context.enterScope();
  for (const auto &param : Proto->getParams())
    context.declareObject(
        param->getName(),
        {scalarType(param->getType()), param->getDimensions()},
        param->getLocation());
  Block->checkInCurrentScope(context);
  context.leaveScope();
  return {ScalarType::Void, {}};
}

// Validate a global variable type and add it to file scope.
MiniCType GlobVarDeclAST::check(SemanticContext &context) {
  context.declareObject(getName(), objectType(Type, Sizes, Loc), Loc);
  return {ScalarType::Void, {}};
}

// Validate a local variable type and add it to the current block scope.
MiniCType VarDeclAST::check(SemanticContext &context) {
  context.declareObject(getName(), objectType(Type, Sizes, Loc), Loc);
  return {ScalarType::Void, {}};
}

// Check all declarations and statements using the active scope.
void BlockAST::checkInCurrentScope(SemanticContext &context) {
  for (const auto &decl : LocalDecls)
    decl->check(context);
  // Check every statement, including those after a return.
  for (const auto &statement : Stmts)
    statement->check(context);
}

// Check a nested block in its own lexical scope.
MiniCType BlockAST::check(SemanticContext &context) {
  context.enterScope();
  checkInCurrentScope(context);
  context.leaveScope();
  return {ScalarType::Void, {}};
}

// Check the condition and each branch.
MiniCType IfExprAST::check(SemanticContext &context) {
  requireCondition(Cond->check(context), Loc);
  // Both branches need checking even when the condition is a constant.
  Then->check(context);
  if (Else)
    Else->check(context);
  return {ScalarType::Void, {}};
}

// Check the loop condition and body.
MiniCType WhileExprAST::check(SemanticContext &context) {
  requireCondition(Cond->check(context), Loc);
  Body->check(context);
  return {ScalarType::Void, {}};
}

// Check an explicit return against the enclosing function signature.
MiniCType ReturnAST::check(SemanticContext &context) {
  MiniCType target{context.ReturnType, {}};
  if (!Val) {
    if (target.Scalar != ScalarType::Void)
      reportError(ErrKind::Type, Loc, "non-void function must return a value");
  } else {
    if (target.Scalar == ScalarType::Void)
      reportError(ErrKind::Type, Loc, "void function cannot return a value");
    requireWidening(Val->check(context), target, "return value", Loc);
  }
  return {ScalarType::Void, {}};
}

// Resolve a variable and determine the type left after its subscripts.
MiniCType VariableASTnode::checkAddress(SemanticContext &context) {
  const auto *symbol = context.lookup(Name);
  if (!symbol)
    reportError(ErrKind::Scope, Loc,
                "use of undeclared variable '" + Name + "'");
  if (symbol->IsFunction)
    reportError(ErrKind::Type, Loc,
                "function '" + Name + "' used as a variable");
  MiniCType type = symbol->Type;
  if (Indices.size() > type.Shape.size())
    reportError(ErrKind::Type, Loc, "too many indices for '" + Name + "'");
  for (const auto &index : Indices) {
    if (!(index->check(context) == MiniCType{ScalarType::Int, {}}))
      reportError(ErrKind::Type, Loc, "array index must have type int");
  }
  // Each index consumes one dimension. A partial access can still denote a row.
  type.Shape.erase(type.Shape.begin(), type.Shape.begin() + Indices.size());
  return type;
}

// Require a variable read to produce a scalar value.
MiniCType VariableASTnode::check(SemanticContext &context) {
  auto type = checkAddress(context);
  if (type.isArray())
    reportError(ErrKind::Type, Loc,
                "array '" + Name + "' requires an index for each dimension");
  return type;
}

// Check the assignment target and the conversion of the assigned value.
MiniCType AssignmentAST::check(SemanticContext &context) {
  auto target = Target->checkAddress(context);
  const auto &name = Target->getName();
  if (target.isArray())
    reportError(ErrKind::Type, Loc,
                "assignment to array '" + name + "' requires a scalar element");
  requireWidening(AssignedValue->check(context), target,
                  "assignment to '" + name + "'", Loc);
  return target;
}

// Resolve the callee and check argument count, types, and array shapes.
MiniCType ArgsAST::check(SemanticContext &context) {
  const auto *function = context.lookup(Callee);
  if (!function)
    reportError(ErrKind::Scope, Loc,
                "use of undeclared function '" + Callee + "'");
  if (!function->IsFunction)
    reportError(ErrKind::Type, Loc, "cannot call variable '" + Callee + "'");
  if (ArgsList.size() != function->Parameters.size())
    reportError(ErrKind::Arity, Loc,
                "'" + Callee + "' expects " +
                    std::to_string(function->Parameters.size()) +
                    " arguments, got " + std::to_string(ArgsList.size()));

  for (size_t i = 0; i < ArgsList.size(); ++i) {
    const auto &parameter = function->Parameters[i];
    if (parameter.isArray()) {
      // Whole arrays and subarrays are passed by address. Check their shape
      // before LLVM lowers both forms to an opaque pointer.
      auto *variable = ArgsList[i]->asVariable();
      if (!variable)
        reportError(ErrKind::Type, Loc,
                    "expected array argument to '" + Callee + "'");
      if (!compatibleParameter(variable->checkAddress(context), parameter))
        reportError(ErrKind::Type, variable->Loc,
                    "incompatible array element type or shape for '" +
                        variable->getName() + "'");
    } else {
      requireWidening(ArgsList[i]->check(context), parameter,
                      "argument to '" + Callee + "'", Loc);
    }
  }
  return function->Type;
}

// Check the operand and compute the unary result type.
MiniCType UnaryExprAST::check(SemanticContext &context) {
  auto operand = Operand->check(context);
  if (!operand.isNumeric())
    reportError(ErrKind::Type, Loc,
                Operation == '!' ? "logical '!' requires a scalar value"
                                 : "unary '-' requires an integer or a float");
  if (Operation == '!')
    return {ScalarType::Bool, {}};
  return {std::max(operand.Scalar, ScalarType::Int), {}};
}

// Check both operands and compute the binary expression type.
MiniCType ExprAST::check(SemanticContext &context) {
  // Type both operands even when short-circuiting can skip the RHS at runtime.
  auto left = Left->check(context);
  auto right = Right->check(context);
  if (Op == "&&" || Op == "||") {
    requireCondition(left, Loc);
    requireCondition(right, Loc);
    return {ScalarType::Bool, {}};
  }
  if (!left.isNumeric() || !right.isNumeric())
    reportError(ErrKind::Type, Loc,
                "binary operands must be bools, integers, or floats");

  // Arithmetic promotes bool to int. Lowering uses this common operand type
  // even when a comparison produces a bool result.
  OperandType = std::max({left.Scalar, right.Scalar, ScalarType::Int});
  if (Op == "%" && OperandType == ScalarType::Float)
    reportError(ErrKind::Type, Loc, "operator '%' requires integer operands");
  if (Op == "+" || Op == "-" || Op == "*" || Op == "/" || Op == "%")
    return {OperandType, {}};
  return {ScalarType::Bool, {}};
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

// Map each MiniC scalar type to its LLVM representation.
static Type *getLLVMType(ScalarType type) {
  switch (type) {
  case ScalarType::Bool: return Type::getInt1Ty(TheContext);
  case ScalarType::Int: return Type::getInt32Ty(TheContext);
  case ScalarType::Float: return Type::getFloatTy(TheContext);
  case ScalarType::Void: return Type::getVoidTy(TheContext);
  }
  llvm_unreachable("unknown MiniC type");
}

// Resolve a scalar type name to its LLVM representation.
static Type *getLLVMType(StringRef type) {
  return getLLVMType(scalarType(type));
}

// Build nested LLVM array types from the innermost dimension outward.
static Type *getObjectType(const std::string &type, const Dimensions &sizes,
                           bool arrayParameter = false) {
  Type *objectType = getLLVMType(type);
  // An array parameter points to an element of its outermost dimension.
  size_t firstDimension = arrayParameter ? 1 : 0;
  for (size_t i = sizes.size(); i > firstDimension; --i)
    objectType = ArrayType::get(objectType, sizes[i - 1]);
  return objectType;
}

// Create or reuse the LLVM declaration for a checked signature.
static Function *declareFunction(const FunctionPrototypeAST &prototype) {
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
  if (existing != NamedFunctions.end())
    return existing->second;

  Function *function = Function::Create(
      functionType,
      Function::ExternalLinkage,
      name,
      TheModule.get());

  NamedFunctions[name] = function;
  ArrayParameterTypes.emplace(function, std::move(arrayParameterTypes));
  return function;
}

// Find the LLVM storage for the nearest local declaration.
static const Storage *lookupLocal(const std::string &name) {
  for (auto scope = LocalScopes.rbegin(); scope != LocalScopes.rend(); ++scope) {
    auto it = scope->find(name); 
    if (it != scope->end())
      return &it->second;
  }
  return nullptr; 
}

// Check whether the current LLVM block can still accept instructions.
static bool currentBlockHasTerminator() {
  BasicBlock *block = Builder.GetInsertBlock();
  return block && !block->empty() && block->back().isTerminator();
}

// Semantic analysis has already validated the conversion.
static Value *emitWidening(Value *value, Type *targetType) {
  Type *sourceType = value->getType();
  if (sourceType == targetType)
    return value;
  if (targetType->isIntegerTy(32))
    return Builder.CreateZExt(value, targetType);
  if (sourceType->isIntegerTy(1))
    return Builder.CreateUIToFP(value, targetType);
  return Builder.CreateSIToFP(value, targetType);
}

// Convert a checked scalar condition to the i1 required by a branch.
static Value *codegenCondition(Value *value) {
  Type *type = value->getType();
  if (type->isIntegerTy(1))
    return value;
  if (type->isIntegerTy(32))
    return Builder.CreateICmpNE(value, Builder.getInt32(0), "condition");

  assert(type->isFloatTy());
  return Builder.CreateFCmpUNE(value, ConstantFP::get(type, 0.0), "condition");
}

// AST codegen methods. 

// Emit an i32 constant for an integer literal.
Value *IntASTnode::codegen() {
  return ConstantInt::get(
    getLLVMType("int"),
    Val, 
    true
  );
}

// Emit a single-precision constant for a float literal.
Value *FloatASTnode::codegen() {
  return ConstantFP::get(
    getLLVMType("float"),
    Val
  );
}

// Emit an i1 constant for a bool literal.
Value *BoolASTnode::codegen() {
  return ConstantInt::get(getLLVMType("bool"), Bool ? 1 : 0);
}

// Find a variable's address or compute the address of its indexed element.
Storage VariableASTnode::codegenAddress() {
  const Storage *storage = lookupLocal(Name);
  if (!storage)
    storage = &GlobalNamedValues.at(Name);
  if (Indices.empty())
    return *storage;

  std::vector<Value *> indices;
  // Local and global addresses point to the whole array. An array parameter
  // already points to its first outer element, so it needs no leading zero.
  if (!storage->IsArrayParameter)
    indices.push_back(Builder.getInt32(0));

  Type *elementType = storage->StoredType;
  for (size_t i = 0; i < Indices.size(); ++i) {
    if (i != 0 || !storage->IsArrayParameter)
      elementType = cast<ArrayType>(elementType)->getElementType();
    indices.push_back(Indices[i]->codegen());
  }

  Value *address = Builder.CreateGEP(storage->StoredType, storage->Address,
                                     indices, Name + ".element");
  return {address, elementType};
}

// Load a checked scalar from its address.
Value *VariableASTnode::codegen() {
  Storage storage = codegenAddress();
  return Builder.CreateLoad(storage.StoredType, storage.Address, Name + ".value");
}

// Pass a pointer to the first element of an array or subarray.
Value *VariableASTnode::codegenArrayArgument() {
  Storage storage = codegenAddress();
  if (storage.IsArrayParameter)
    return storage.Address;

  Value *indices[] = {Builder.getInt32(0), Builder.getInt32(0)};
  return Builder.CreateGEP(storage.StoredType, storage.Address, indices, Name + ".data");
}

// Allocate local storage and zero array elements when the declaration executes.
Value *VarDeclAST::codegen() {
  // Reserve storage once per call. Zero an array when execution reaches its
  // declaration so each loop iteration sees a freshly initialized array.
  IRBuilder<> entryBuilder(CurrentFunctionEntry, CurrentFunctionEntry->begin());
  llvm::Type *objectType = getObjectType(Type, Sizes);
  AllocaInst *allocation = entryBuilder.CreateAlloca(objectType, nullptr, getName());
  if (objectType->isArrayTy())
    Builder.CreateStore(Constant::getNullValue(objectType), allocation);
  LocalScopes.back().emplace(getName(), Storage{allocation, objectType});
  return allocation;
}

// Create a zero-initialized LLVM global with external linkage.
Value *GlobVarDeclAST::codegen() {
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

// Lower a binary expression, including short-circuit control flow.
Value *ExprAST::codegen() {
  Value *left = Left->codegen();

  if (Op == "&&" || Op == "||") {
    BasicBlock *leftBlock = Builder.GetInsertBlock();

    Function *function = leftBlock->getParent();
    BasicBlock *rightBlock =
        BasicBlock::Create(TheContext, "logic.rhs", function);
    BasicBlock *mergeBlock =
        BasicBlock::Create(TheContext, "logic.end", function);
    Value *leftCondition = codegenCondition(left);

    // The left operand either determines the result or sends control to the RHS.
    if (Op == "&&")
      Builder.CreateCondBr(leftCondition, rightBlock, mergeBlock);
    else
      Builder.CreateCondBr(leftCondition, mergeBlock, rightBlock);

    Builder.SetInsertPoint(rightBlock);
    Value *right = Right->codegen();
    Value *rightCondition = codegenCondition(right);
    BasicBlock *rightEnd = Builder.GetInsertBlock();
    Builder.CreateBr(mergeBlock);

    Builder.SetInsertPoint(mergeBlock);
    // Select the short-circuit constant or the RHS value by predecessor block.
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

  Type *commonType = getLLVMType(OperandType);
  left = emitWidening(left, commonType);
  right = emitWidening(right, commonType);
  const bool useFloat = OperandType == ScalarType::Float;

  if (Op == "+" || Op == "-" || Op == "*" || Op == "/" || Op == "%") {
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
    llvm_unreachable("unknown binary operator");
  }

  if (useFloat)
    return Builder.CreateFCmp(floatPredicate, left, right, "cmptmp");
  return Builder.CreateICmp(intPredicate, left, right, "cmptmp");
}

// Emit declarations and statements in the current scope.
Value *BlockAST::codegenContents() {
  Value *lastValue = nullptr; 

  for (auto &declaration : LocalDecls) {
    declaration->codegen();
  }

  // All statements have been checked. A terminator ends emission on this path.
  for (auto &statement : Stmts) {
    if (currentBlockHasTerminator())
      break;
    lastValue = statement->codegen();
  }

  return lastValue;
}

// Emit a nested block in its own local scope.
Value *BlockAST::codegen() {
  LocalScopes.push_back({});
  Value *lastValue = codegenContents();
  LocalScopes.pop_back();
  return lastValue;
}

// Emit a function body in the scope that already holds its parameters.
Value *BlockAST::codegenInCurrentScope() {
  return codegenContents();
}

// Bind parameters, emit the function body, and finish any fallthrough path.
Value *FunctionDeclAST::codegen() {
  Function *function = NamedFunctions.at(Proto->getName());

  BasicBlock *entry = BasicBlock::Create(TheContext, "entry", function);
  Builder.SetInsertPoint(entry);
  CurrentFunctionEntry = entry;

  LocalScopes.emplace_back();

  unsigned index = 0;
  for (Argument &argument : function->args()) {
    const auto &parameter = Proto->getParams().at(index);
    Type *elementType = ArrayParameterTypes.at(function).at(index++);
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
      // A caller may discard the result of a function that falls through.
      Builder.CreateRet(PoisonValue::get(returnType));
    }
  }

  LocalScopes.pop_back();
  CurrentFunctionEntry = nullptr;
  return function;
}

// Branch on the condition and join paths that fall through.
Value *IfExprAST::codegen() {
  BasicBlock *currentBlock = Builder.GetInsertBlock();

  Function *function = currentBlock->getParent();
  BasicBlock *thenBlock = BasicBlock::Create(TheContext, "if.then", function);
  BasicBlock *elseBlock = BasicBlock::Create(TheContext, "if.else", function);
  BasicBlock *mergeBlock = BasicBlock::Create(TheContext, "if.end", function);

  Value *condition = codegenCondition(Cond->codegen());
  Builder.CreateCondBr(condition, thenBlock, elseBlock);

  Builder.SetInsertPoint(thenBlock);
  Then->codegen();
  bool thenTerminated = currentBlockHasTerminator();
  if (!thenTerminated)
    Builder.CreateBr(mergeBlock);

  Builder.SetInsertPoint(elseBlock);
  if (Else)
    Else->codegen();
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

// Emit the condition, loop body, and exit blocks.
Value *WhileExprAST::codegen() {
  BasicBlock *currentBlock = Builder.GetInsertBlock();

  Function *function = currentBlock->getParent();
  BasicBlock *conditionBlock =
      BasicBlock::Create(TheContext, "while.cond", function);
  BasicBlock *bodyBlock =
      BasicBlock::Create(TheContext, "while.body", function);
  BasicBlock *exitBlock =
      BasicBlock::Create(TheContext, "while.exit", function);

  Builder.CreateBr(conditionBlock);

  Builder.SetInsertPoint(conditionBlock);
  Value *condition = codegenCondition(Cond->codegen());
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

// Emit the explicit return and any widening required by the signature.
Value *ReturnAST::codegen() {
  if (!Val)
    return Builder.CreateRetVoid();

  Type *returnType = Builder.GetInsertBlock()->getParent()->getReturnType();
  return Builder.CreateRet(emitWidening(Val->codegen(), returnType));
}

// Lower arguments according to the callee's LLVM signature.
Value *ArgsAST::codegen() {
  Function *function = NamedFunctions.at(Callee);
  FunctionType *functionType = function->getFunctionType();
  const auto &arrayParameterTypes = ArrayParameterTypes.at(function);
  std::vector<Value *> arguments;
  for (size_t i = 0; i < ArgsList.size(); ++i) {
    if (arrayParameterTypes[i])
      arguments.push_back(ArgsList[i]->asVariable()->codegenArrayArgument());
    else
      arguments.push_back(emitWidening(ArgsList[i]->codegen(), functionType->getParamType(i)));
  }

  return Builder.CreateCall(function, arguments,
                            functionType->getReturnType()->isVoidTy() ? "" : "calltmp");
}

// Emit logical negation or numeric negation.
Value *UnaryExprAST::codegen() {
  Value *value = Operand->codegen();
  if (Operation == '!')
    return Builder.CreateNot(codegenCondition(value), "nottmp");
  if (value->getType()->isFloatTy())
    return Builder.CreateFNeg(value, "fnegtmp");
  return Builder.CreateNeg(emitWidening(value, getLLVMType(ScalarType::Int)), "negtmp");
}

// Store the converted value and yield it for use in enclosing expressions.
Value *AssignmentAST::codegen() {
  Storage target = Target->codegenAddress();
  Value *value = emitWidening(AssignedValue->codegen(), target.StoredType);
  Builder.CreateStore(value, target.Address);
  return value;
}

// An empty statement has no runtime effect.
Value *EmptyStmtAST::codegen() {
  return nullptr;
}

// Create the LLVM signature ahead of emitting the function body.
void FunctionDeclAST::declareCodegen() {
  declareFunction(*getPrototype());
}

// Register the external function signature for call lowering.
void ExternDeclAST::declareCodegen() {
  declareFunction(*getPrototype());
}

// Lower an external prototype to an LLVM function declaration.
Value *ExternDeclAST::codegen() {
  return declareFunction(*getPrototype());
}

// Emit declarations and globals before lowering function bodies.
Value *ProgramAST::codegen() {
  // Semantic analysis has already enforced source-order visibility. Create
  // LLVM declarations up front so lowering can look up the approved names.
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
// Main driver code.
//===----------------------------------------------------------------------===//

// Parse and check the input, then verify and write the generated LLVM IR.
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

  // Source positions are one-based.
  lineNo = 1;
  columnNo = 1;

  // Get the first token and parse from there.
  getNextToken();

  auto program = parser();
  fclose(pFile);
  printf("********************* AST (begin) *******************************\n");
  printf("%s\n", program->to_tree_string().c_str());
  printf("********************* AST (end) *********************************\n");

  SemanticContext semantics;
  program->check(semantics);

  TheModule = std::make_unique<Module>("mini-c", TheContext);
  program->codegen();

  auto Filename = "output.ll";
  if (verifyModule(*TheModule, &errs())) {
    std::remove(Filename);
    fprintf(stderr, "LLVM module verification failed\n");
    return 2;
  }

  std::error_code EC;
  raw_fd_ostream dest(Filename, EC, sys::fs::OF_None);

  if (EC) {
    errs() << "Could not open file: " << Filename << ": " << EC.message()
           << '\n';
    return 1;
  }
  TheModule->print(dest, nullptr);
  dest.close();
  if (dest.has_error()) {
    errs() << "Could not write file: " << Filename << ": "
           << dest.error().message() << '\n';
    dest.clear_error();
    std::remove(Filename);
    return 1;
  }

  fprintf(stderr, "Compilation succeeded\n");
  return 0;
}
