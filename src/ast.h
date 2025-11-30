#ifndef AST_H
#define AST_H

#include "codegen.h"

#include <vector>
#include <string>
#include <memory>

struct ASTNode;
struct ProgramNode;
struct FunctionNode;
struct BlockNode;
struct StatementNode;
struct LetStatementNode;
struct ReturnStatementNode;
struct IfStatementNode;
struct ExpressionStatementNode;
struct ExpressionNode;
struct BinaryExpressionNode;
struct UnaryExpressionNode;
struct NumberLiteralNode;
struct VariableNode;
struct CallExpressionNode;

struct ASTNode {
    virtual ~ASTNode() = default;
};

struct ProgramNode : public ASTNode {
    std::vector<std::unique_ptr<FunctionNode>> functions;

    void codeGen(CodeGenContext& codegen_context);
};

struct FunctionNode : public ASTNode {
    std::string name;
    std::vector<std::string> parameters;
    std::unique_ptr<BlockNode> body;

    void codeGen(CodeGenContext& codegen_context);
};

struct BlockNode : public ASTNode {
    std::vector<std::unique_ptr<StatementNode>> statements;

    void codeGen(CodeGenContext& codegen_context);
};

struct StatementNode : public ASTNode {
    virtual void codeGen(CodeGenContext& codegen_context) = 0;
};

struct LetStatementNode : public StatementNode {
    std::string variable;
    std::unique_ptr<ExpressionNode> initializer;

    void codeGen(CodeGenContext& codegen_context);
};

struct ReturnStatementNode : public StatementNode {
    std::unique_ptr<ExpressionNode> expression;

    void codeGen(CodeGenContext& codegen_context);
};

struct IfStatementNode : public StatementNode {
    std::unique_ptr<ExpressionNode> condition;
    std::unique_ptr<BlockNode> then_block;
    std::unique_ptr<BlockNode> else_block;

    void codeGen(CodeGenContext& codegen_context);
};

struct ExpressionStatementNode : public StatementNode {
    std::unique_ptr<ExpressionNode> expression;

    void codeGen(CodeGenContext& codegen_context);
};

enum class BinaryOperator {
    Plus,
    Minus,
    Star,
    Slash,
    Less,
    Great,
    EqualEqual
};

struct ExpressionNode : public ASTNode {
    virtual llvm::Value* codeGen(CodeGenContext& codegen_context) = 0;
};

struct BinaryExpressionNode : public ExpressionNode {
    std::unique_ptr<ExpressionNode> left;
    std::unique_ptr<ExpressionNode> right;
    BinaryOperator op;

    llvm::Value* codeGen(CodeGenContext& codegen_context);
};

enum class UnaryOperator {
    Minus
};

struct UnaryExpressionNode : public ExpressionNode {
    std::unique_ptr<ExpressionNode> expression;
    UnaryOperator op;

    llvm::Value* codeGen(CodeGenContext& codegen_context);
};

struct NumberLiteralNode : public ExpressionNode {
    int64_t value;

    llvm::Value* codeGen(CodeGenContext& codegen_context);
};

struct VariableNode : public ExpressionNode {
    std::string variable;

    llvm::Value* codeGen(CodeGenContext& codegen_context);
};

struct CallExpressionNode : public ExpressionNode {
    std::string function;
    std::vector<std::unique_ptr<ExpressionNode>> arguments;

    llvm::Value* codeGen(CodeGenContext& codegen_context);
};

void ProgramNode::codeGen(CodeGenContext& codegen_context) {
    for(auto& function : functions) {
        function->codeGen(codegen_context);
    }
}

void FunctionNode::codeGen(CodeGenContext& codegen_context){
    std::vector<llvm::Type*> parameter_types(parameters.size(), llvm::Type::getInt64Ty(codegen_context.context));
    llvm::FunctionType* function_type = llvm::FunctionType::get(llvm::Type::getInt64Ty(codegen_context.context), parameter_types, false);
    llvm::Function* function = llvm::Function::Create(function_type, llvm::Function::ExternalLinkage, name, codegen_context.module.get());
    llvm::BasicBlock* entry = llvm::BasicBlock::Create(codegen_context.context, "entry", function);
    codegen_context.builder.SetInsertPoint(entry);
    codegen_context.symbol_table.clear();
    
    for(unsigned int i = 0; i < parameters.size(); i++) {
        llvm::Argument* argument = function->getArg(i);
        argument->setName(parameters[i]);
        codegen_context.symbol_table[parameters[i]] = argument;
    }

    body->codeGen(codegen_context);

    // If it didnt return anything return 0
    if (!codegen_context.builder.GetInsertBlock()->getTerminator()) {
        codegen_context.builder.CreateRet(llvm::ConstantInt::get(codegen_context.context, llvm::APInt(64, 0, true)));
    }
}

void BlockNode::codeGen(CodeGenContext& codegen_context) {
    for(auto& statement : statements) {
        statement->codeGen(codegen_context);
    }
}

void LetStatementNode::codeGen(CodeGenContext& codegen_context) {
    llvm::Value* value = initializer->codeGen(codegen_context);
    codegen_context.symbol_table[variable] = value;
}

void ReturnStatementNode::codeGen(CodeGenContext& codegen_context) {
    llvm::Value* return_value = expression->codeGen(codegen_context);

    codegen_context.builder.CreateRet(return_value);
}

void IfStatementNode::codeGen(CodeGenContext& codegen_context) {
    llvm::Function* function = codegen_context.builder.GetInsertBlock()->getParent();

    llvm::BasicBlock* then_block_entry = llvm::BasicBlock::Create(codegen_context.context, "then");
    llvm::BasicBlock* else_block_entry = llvm::BasicBlock::Create(codegen_context.context, "else");
    llvm::BasicBlock* merge_block_entry = llvm::BasicBlock::Create(codegen_context.context, "merge");

    llvm::Value* condition_value = condition->codeGen(codegen_context);
    codegen_context.builder.CreateCondBr(condition_value, then_block_entry, else_block_entry);
    
    function->insert(function->end(), then_block_entry);
    codegen_context.builder.SetInsertPoint(then_block_entry);
    then_block->codeGen(codegen_context);
    if (!codegen_context.builder.GetInsertBlock()->getTerminator()) { // Only branch if we didnt return
        codegen_context.builder.CreateBr(merge_block_entry);
    }

    function->insert(function->end(), else_block_entry); // Insert here to have good ordering of blocks in IR for nested ifs
    codegen_context.builder.SetInsertPoint(else_block_entry);
    if(else_block != nullptr) else_block->codeGen(codegen_context);
    if (!codegen_context.builder.GetInsertBlock()->getTerminator()) {
        codegen_context.builder.CreateBr(merge_block_entry);
    }

    function->insert(function->end(), merge_block_entry);
    codegen_context.builder.SetInsertPoint(merge_block_entry);
}

void ExpressionStatementNode::codeGen(CodeGenContext& codegen_context) {
    expression->codeGen(codegen_context);
}

llvm::Value* BinaryExpressionNode::codeGen(CodeGenContext& codegen_context) {
    llvm::Value* left_value = left->codeGen(codegen_context);
    llvm::Value* right_value = right->codeGen(codegen_context);

    if(op == BinaryOperator::Plus) {
        return codegen_context.builder.CreateAdd(left_value, right_value, "plus_temp");
    }
    else if(op == BinaryOperator::Minus) {
        return codegen_context.builder.CreateSub(left_value, right_value, "minus_temp");
    }
    else if(op == BinaryOperator::Star) {
        return codegen_context.builder.CreateMul(left_value, right_value, "star_temp");
    }
    else if(op == BinaryOperator::Slash) {
        return codegen_context.builder.CreateSDiv(left_value, right_value, "slash_temp");
    }
    else if(op == BinaryOperator::Less) {
        return codegen_context.builder.CreateICmpSLT(left_value, right_value, "less_temp");
    }
    else if(op == BinaryOperator::Great) {
        return codegen_context.builder.CreateICmpSGT(left_value, right_value, "great_temp");
    }
    else {
        return codegen_context.builder.CreateICmpEQ(left_value, right_value, "equal_equal_temp");
    }
}

llvm::Value* UnaryExpressionNode::codeGen(CodeGenContext& codegen_context) {
    llvm::Value* expression_value = expression->codeGen(codegen_context);

    // Can only be UnaryOperator::Minus
    return codegen_context.builder.CreateNeg(expression_value, "minus_temp");
}

llvm::Value* NumberLiteralNode::codeGen(CodeGenContext& codegen_context) {
    return llvm::ConstantInt::get(codegen_context.context, llvm::APInt(64, value, true));
}

llvm::Value* VariableNode::codeGen(CodeGenContext& codegen_context) {
    return codegen_context.symbol_table[variable];
}

llvm::Value* CallExpressionNode::codeGen(CodeGenContext& codegen_context) {
    if(function == "print") {
        llvm::Value* format_string = codegen_context.builder.CreateGlobalStringPtr("%lld\n");
        llvm::Function* printf_function = codegen_context.module->getFunction("printf");
        
        llvm::Value* argument = arguments[0]->codeGen(codegen_context);
        return codegen_context.builder.CreateCall(printf_function, {format_string, argument});
    }

    llvm::Function* callee = codegen_context.module->getFunction(function);
    
    std::vector<llvm::Value*> argument_values;
    for(auto& arg : arguments) {
        argument_values.push_back(arg->codeGen(codegen_context));
    }

    return codegen_context.builder.CreateCall(callee, argument_values, "call_temp");
}

#endif