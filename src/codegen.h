#ifndef CODEGEN_H
#define CODEGEN_H

#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Module.h>
#include <map>
#include <string>

struct CodeGenContext {
    llvm::LLVMContext context;
    llvm::IRBuilder<> builder;
    std::unique_ptr<llvm::Module> module;

    std::map<std::string, llvm::Value*> symbol_table;

    llvm::Function* current_function;

    CodeGenContext() : builder(context), current_function(nullptr) {
        module = std::make_unique<llvm::Module>("mini", context);

        std::vector<llvm::Type*> printf_args = { llvm::PointerType::get(llvm::Type::getInt8Ty(context), 0) };
        llvm::FunctionType* printf_type = llvm::FunctionType::get(llvm::Type::getInt32Ty(context), printf_args, true);
        llvm::Function::Create(printf_type, llvm::Function::ExternalLinkage, "printf", module.get());
    }
};

#endif