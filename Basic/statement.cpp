/*
 * File: statement.cpp
 * -------------------
 * This file implements the constructor and destructor for
 * the Statement class itself.  Your implementation must do
 * the same for the subclasses you define for each of the
 * BASIC statements.
 */

#include "statement.hpp"


/* Implementation of the Statement class */

int stringToInt(std::string str);

Statement::Statement() = default;

Statement::~Statement() = default;

/* Implementation of RemStatement */

RemStatement::RemStatement(const std::string& comment) : comment(comment) {}

void RemStatement::execute(EvalState &state, Program &program, int &currentLine) {
    // REM statements do nothing - they're just comments
}

/* Implementation of LetStatement */

LetStatement::LetStatement(const std::string& var, Expression *exp) : var(var), exp(exp) {}

LetStatement::~LetStatement() {
    delete exp;
}

void LetStatement::execute(EvalState &state, Program &program, int &currentLine) {
    int value = exp->eval(state);
    state.setValue(var, value);
}

/* Implementation of PrintStatement */

PrintStatement::PrintStatement(Expression *exp) : exp(exp) {}

PrintStatement::~PrintStatement() {
    delete exp;
}

void PrintStatement::execute(EvalState &state, Program &program, int &currentLine) {
    int value = exp->eval(state);
    std::cout << value << std::endl;
}

/* Implementation of InputStatement */

InputStatement::InputStatement(const std::string& var) : var(var) {}

void InputStatement::execute(EvalState &state, Program &program, int &currentLine) {
    std::cout << "? ";
    std::string input;
    std::cin >> input;

    // Try to parse as integer using standard library first
    try {
        size_t pos;
        int value = std::stoi(input, &pos);
        if (pos == input.length()) {
            state.setValue(var, value);
            return;
        }
    } catch (...) {
        // Continue to error handling
    }

    // If parsing fails, show INVALID NUMBER and re-prompt
    std::cout << "INVALID NUMBER" << std::endl;
    std::cout << "? ";
    std::cin >> input;

    try {
        size_t pos;
        int value = std::stoi(input, &pos);
        if (pos == input.length()) {
            state.setValue(var, value);
            return;
        }
    } catch (...) {
        // If still fails, throw error
        error("INVALID NUMBER");
    }
}

/* Implementation of EndStatement */

EndStatement::EndStatement() {}

void EndStatement::execute(EvalState &state, Program &program, int &currentLine) {
    currentLine = -1; // Signal to end program execution
}

/* Implementation of GotoStatement */

GotoStatement::GotoStatement(int lineNumber) : lineNumber(lineNumber) {}

void GotoStatement::execute(EvalState &state, Program &program, int &currentLine) {
    currentLine = lineNumber;
}

/* Implementation of IfStatement */

IfStatement::IfStatement(Expression *exp1, const std::string& op, Expression *exp2, int lineNumber)
    : exp1(exp1), op(op), exp2(exp2), lineNumber(lineNumber) {}

IfStatement::~IfStatement() {
    delete exp1;
    delete exp2;
}

void IfStatement::execute(EvalState &state, Program &program, int &currentLine) {
    int val1 = exp1->eval(state);
    int val2 = exp2->eval(state);
    bool condition = false;

    if (op == "=") {
        condition = (val1 == val2);
    } else if (op == "<") {
        condition = (val1 < val2);
    } else if (op == ">") {
        condition = (val1 > val2);
    } else if (op == "<=") {
        condition = (val1 <= val2);
    } else if (op == ">=") {
        condition = (val1 >= val2);
    } else if (op == "<>") {
        condition = (val1 != val2);
    }

    if (condition) {
        currentLine = lineNumber;
    }
}
