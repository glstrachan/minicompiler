#include "lexer.h"
#include "parser.h"
#include <string>
#include <iostream>
#include <fstream>
#include <sstream>
#include <llvm/ExecutionEngine/ExecutionEngine.h>
#include <llvm/ExecutionEngine/GenericValue.h>
#include <llvm/ExecutionEngine/Interpreter.h>
#include <llvm/Support/TargetSelect.h>

int main(int argc, char** argv) {
    if(argc < 2) {
        std::cout << argv[0] << ": missing input file" << std::endl;
        std::cout << "Usage: " << argv[0] << " test.mini" << std::endl;
        return 1;
    }

    std::ifstream file(argv[1]);
    if(!file.is_open()) {
        std::cout << argv[0] << ": " << argv[1] << ": No such file" << std::endl;
        return 1;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string input = buffer.str();
    file.close();

    // A little test with all of the language features
    // std::string input = "fn fib(n) { if n < 2 { return n; } return fib(n - 1) + fib(n - 2); } fn main() { print(fib(10));  // outputs: 55 \n}";
    std::cout << "Program source: " << std::endl << input << std::endl << std::endl;

    Lexer lexer(input);
    Parser parser(lexer.tokens);
    CodeGenContext codegen_context;
    parser.program->codeGen(codegen_context);

    std::cout << "Program IR: " << std::endl;
    codegen_context.module->print(llvm::outs(), nullptr);

    llvm::InitializeNativeTarget();
    llvm::InitializeNativeTargetAsmPrinter();
    llvm::InitializeNativeTargetAsmParser();

    llvm::ExecutionEngine* engine = llvm::EngineBuilder(std::move(codegen_context.module)).create();
    llvm::Function* main_function = engine->FindFunctionNamed("main");

    std::cout << std::endl << "Program outputs: " << std::endl;

    llvm::GenericValue result = engine->runFunction(main_function, {});
    std::cout << std::endl << "Program returned: " << result.IntVal.getSExtValue() << std::endl;

    return 0;
}