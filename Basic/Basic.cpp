/*
 * File: Basic.cpp
 * ---------------
 * This file is the starter project for the BASIC interpreter.
 */

#include <cctype>
#include <iostream>
#include <string>
#include "exp.hpp"
#include "parser.hpp"
#include "program.hpp"
#include "Utils/error.hpp"
#include "Utils/tokenScanner.hpp"
#include "Utils/strlib.hpp"


/* Function prototypes */

void processLine(std::string line, Program &program, EvalState &state);
Statement *parseStatement(const std::string &line);
void runProgram(Program &program, EvalState &state);
void listProgram(Program &program);
void clearProgram(Program &program, EvalState &state);

/* Main program */

int main() {
    EvalState state;
    Program program;
    //cout << "Stub implementation of BASIC" << endl;
    while (true) {
        try {
            std::string input;
            getline(std::cin, input);
            if (input.empty())
                continue;
            processLine(input, program, state);
        } catch (ErrorException &ex) {
            std::cout << ex.getMessage() << std::endl;
        }
    }
    return 0;
}

/*
 * Function: processLine
 * Usage: processLine(line, program, state);
 * -----------------------------------------
 * Processes a single line entered by the user.  In this version of
 * implementation, the program reads a line, parses it as an expression,
 * and then prints the result.  In your implementation, you will
 * need to replace this method with one that can respond correctly
 * when the user enters a program line (which begins with a number)
 * or one of the BASIC commands, such as LIST or RUN.
 */

void processLine(std::string line, Program &program, EvalState &state) {
    TokenScanner scanner;
    scanner.ignoreWhitespace();
    scanner.scanNumbers();
    scanner.setInput(line);

    if (!scanner.hasMoreTokens()) {
        return;
    }

    std::string firstToken = scanner.nextToken();

    // Check if this is a line number (program line)
    if (scanner.getTokenType(firstToken) == NUMBER) {
        int lineNumber = stringToInteger(firstToken);

        // Check if there's content after the line number
        if (scanner.hasMoreTokens()) {
            // Get the rest of the line after the line number
            size_t pos = line.find_first_not_of(" \t", firstToken.length());
            std::string restOfLine = line.substr(pos);
            program.addSourceLine(lineNumber, line);

            // Parse the statement
            Statement *stmt = parseStatement(restOfLine);
            if (stmt != nullptr) {
                program.setParsedStatement(lineNumber, stmt);
            }
        } else {
            // Empty line number - remove the line
            program.removeSourceLine(lineNumber);
        }
        return;
    }

    // Handle direct commands
    std::string command = toUpperCase(firstToken);

    if (command == "RUN") {
        runProgram(program, state);
    } else if (command == "LIST") {
        listProgram(program);
    } else if (command == "CLEAR") {
        clearProgram(program, state);
    } else if (command == "QUIT") {
        std::exit(0);
    } else if (command == "HELP") {
        std::cout << "Available commands: RUN, LIST, CLEAR, QUIT, HELP" << std::endl;
    } else {
        // Try to parse as a statement for immediate execution
        scanner.saveToken(firstToken);
        Statement *stmt = parseStatement(line);
        if (stmt != nullptr) {
            int dummyLine = -1;
            stmt->execute(state, program, dummyLine);
            delete stmt;
        } else {
            error("Invalid command or statement");
        }
    }
}

Statement *parseStatement(const std::string &line) {
    TokenScanner scanner;
    scanner.ignoreWhitespace();
    scanner.scanNumbers();
    scanner.setInput(line);

    if (!scanner.hasMoreTokens()) {
        return nullptr;
    }

    std::string command = toUpperCase(scanner.nextToken());

    if (command == "REM") {
        std::string comment = line.substr(line.find("REM") + 3);
        return new RemStatement(comment);
    } else if (command == "LET") {
        if (!scanner.hasMoreTokens()) {
            error("LET statement missing variable");
        }
        std::string var = scanner.nextToken();
        if (!scanner.hasMoreTokens() || scanner.nextToken() != "=") {
            error("LET statement missing =");
        }
        std::string exprStr = line.substr(line.find("=") + 1);
        TokenScanner expScanner;
        expScanner.ignoreWhitespace();
        expScanner.scanNumbers();
        expScanner.setInput(exprStr);
        Expression *exp = parseExp(expScanner);
        return new LetStatement(var, exp);
    } else if (command == "PRINT") {
        std::string exprStr = line.substr(line.find("PRINT") + 5);
        TokenScanner expScanner;
        expScanner.ignoreWhitespace();
        expScanner.scanNumbers();
        expScanner.setInput(exprStr);
        Expression *exp = parseExp(expScanner);
        return new PrintStatement(exp);
    } else if (command == "INPUT") {
        if (!scanner.hasMoreTokens()) {
            error("INPUT statement missing variable");
        }
        std::string var = scanner.nextToken();
        return new InputStatement(var);
    } else if (command == "END") {
        return new EndStatement();
    } else if (command == "GOTO") {
        if (!scanner.hasMoreTokens()) {
            error("GOTO statement missing line number");
        }
        int lineNumber = stringToInteger(scanner.nextToken());
        return new GotoStatement(lineNumber);
    } else if (command == "IF") {
        size_t thenPos = line.find(" THEN ");
        if (thenPos == std::string::npos) {
            error("IF statement missing THEN");
        }
        std::string condition = line.substr(2, thenPos - 2);
        std::string targetLine = line.substr(thenPos + 6);

        // Parse condition
        TokenScanner condScanner;
        condScanner.ignoreWhitespace();
        condScanner.scanNumbers();
        condScanner.setInput(condition);

        TokenScanner exp1Scanner;
        exp1Scanner.ignoreWhitespace();
        exp1Scanner.scanNumbers();
        exp1Scanner.setInput(condScanner.nextToken());
        Expression *exp1 = parseExp(exp1Scanner);

        std::string op = condScanner.nextToken();

        TokenScanner exp2Scanner;
        exp2Scanner.ignoreWhitespace();
        exp2Scanner.scanNumbers();
        exp2Scanner.setInput(condScanner.nextToken());
        Expression *exp2 = parseExp(exp2Scanner);

        int lineNumber = stringToInteger(targetLine);
        return new IfStatement(exp1, op, exp2, lineNumber);
    } else {
        // Try to parse as an expression (for PRINT)
        scanner.saveToken(command);
        TokenScanner expScanner;
        expScanner.ignoreWhitespace();
        expScanner.scanNumbers();
        expScanner.setInput(line);
        Expression *exp = parseExp(expScanner);
        if (exp != nullptr) {
            return new PrintStatement(exp);
        }
        return nullptr;
    }
}

void runProgram(Program &program, EvalState &state) {
    int currentLine = program.getFirstLineNumber();
    while (currentLine != -1) {
        Statement *stmt = program.getParsedStatement(currentLine);
        if (stmt == nullptr) {
            error("Line " + integerToString(currentLine) + " has no parsed statement");
        }
        stmt->execute(state, program, currentLine);
        if (currentLine != -1) {
            currentLine = program.getNextLineNumber(currentLine);
        }
    }
}

void listProgram(Program &program) {
    int currentLine = program.getFirstLineNumber();
    while (currentLine != -1) {
        std::cout << program.getSourceLine(currentLine) << std::endl;
        currentLine = program.getNextLineNumber(currentLine);
    }
}

void clearProgram(Program &program, EvalState &state) {
    program.clear();
    state.Clear();
}

