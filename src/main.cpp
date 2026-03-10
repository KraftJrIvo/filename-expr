
#include <cmath>
#include <cstddef>
#include <iostream>
#include <memory>
#include <string>
#include <map>
#include <set>
#include <list>

#include "raylib.h"

#define TXT_SZ 128

double factorial(double val) {
	return std::tgamma(val + 1);
}

bool string2double(const std::string str, double& d) {
	char * pEnd = NULL;
	d = strtod(str.c_str(), &pEnd);
	if (*pEnd)
		return false;
	return true;
}

enum class Operator {
	NON,
	ADD,
	SUB,
	MUL,
	DIV,
	POW,
	FCT,
};

std::map<char, Operator> OperatorChars = {
	{'+', Operator::ADD},
	{'-', Operator::SUB},
	{'m', Operator::MUL},
	{'d', Operator::DIV},
	{'^', Operator::POW},
	{'!', Operator::FCT}
};

bool operatorUnaryLeft(Operator op) { return op == Operator::ADD || op == Operator::SUB; }
bool operatorUnaryRight(Operator op) { return op == Operator::FCT; }

std::string getOperatorChars() {
	std::string chars = "";
	for (auto& oc : OperatorChars)
		chars += oc.first;
	return chars;
}

struct Token;
typedef std::shared_ptr<Token> TokenPtr;
struct Token {
	Operator op = Operator::NON;
	double val = NAN;
	int depth = 0;
	
	double evaluate(double l, double r) {
		if (op == Operator::NON)
			return val;
		switch (op) {
			case Operator::ADD:
				return l + r;
			case Operator::SUB:
				return l - r;
			case Operator::MUL:
				return l * r;
			case Operator::DIV:
				return l / r;
			case Operator::POW:
				return std::pow(l, r);
			case Operator::FCT:
				return factorial(l);
			default:
				return NAN;
		}
	}

	int priority() {
		switch (op) {
		case Operator::ADD:
		case Operator::SUB:
				return depth;
		case Operator::MUL:
		case Operator::DIV:
				return depth + 1;
		case Operator::POW:
		case Operator::FCT:
				return depth + 2;
		default:
			return depth + 3;
		};
	}

	static TokenPtr create(Operator op, double val = NAN, int depth = 0) {
		return std::make_shared<Token>(Token{op, val, depth});
	}
};

std::string extractFilenameExp(const std::string& filename) {
	auto sp1 = filename.find_last_of("/");
	auto sp2 = filename.find_last_of("\\");
	auto slashpos = std::max((sp1 != std::string::npos) * sp1, (sp2 != std::string::npos) * sp2);
	auto ep = filename.find_last_of(".");
	auto extpos = std::min(filename.length(), ep);
	std::string expr = filename.substr(slashpos + 1, extpos - slashpos - 1);
	return expr;
}

 std::string biteChars(std::string& str, const std::string& chars) {
	size_t pos = 0;
	while ((pos < str.length()) && chars.find(str[pos]) != std::string::npos)
		pos++;
	auto bite = str.substr(0, pos);
	str = str.substr(pos, str.length() - pos);
	return bite;
}

void eatWhitespace(std::string& str) {
	biteChars(str, " \t");
}

int consumeBrackets(std::string& str) {
	auto brs = biteChars(str, "()");
	int d = 0;
	for (auto c : brs)
		d += (c == '(') ? 1 : -1;
	return d;
}

int munchWhitespaceWhileTrackingBrackets(std::string& str) {
	size_t l;
	int d = 0;
	do {
		l = str.length();
		eatWhitespace(str);
		d += consumeBrackets(str);
	} while (l != str.length());
	return d;
}

TokenPtr gulpToken(std::string& str, int depth, std::string& err) {
	if (str.length()) {
		static std::string numChars = "0123456789.";
		static std::string opChars = getOperatorChars();
		if (numChars.find(str[0]) != std::string::npos) {
			std::string numStr = biteChars(str, numChars);
			double num; bool okNum = string2double(numStr, num);
			if (!okNum) {
				err = "BAD NUMBER TOKEN"; 
				return nullptr;
			}
			return Token::create(Operator::NON, num, depth);
		} else if (opChars.find(str[0]) != std::string::npos) {
			std::string opStr = biteChars(str, opChars);
			if (opStr.length() > 1) {
				err = "BAD OPERATOR TOKEN"; 
				return nullptr;
			} else {
				return Token::create(OperatorChars[opStr[0]], NAN, depth);
			}
		}

	}
	return nullptr;
}

std::list<TokenPtr> tokenizeExpr(std::string str, std::string& err) {
	std::list<TokenPtr> toks;
	int depth = 0;
	while (str.length()) {
		depth += munchWhitespaceWhileTrackingBrackets(str);
		auto tok = gulpToken(str, depth, err);
		if (str.length() && !tok) {
			err = "TOKEN ERR: " + err;
			return {};
		}
		if (tok) toks.push_back(tok);
	}
	return toks;
}

void printlist(const std::list<TokenPtr>& toks) {
	for (auto& tok : toks)
		std::cout << "[" << tok->val << "," << tok->depth << "," << tok->priority() << "] ";
	std::cout << "\n";
}

double evaluateExpr(const std::string& expr, std::string& err) {
	auto toks = tokenizeExpr(expr, err);
	if (err.length())
		return NAN;
	bool reduced = true;
	while (reduced && toks.size() > 1) {
		//printlist(toks);
		reduced = false;
		
		int maxP = -1;
		TokenPtr maxPtok = nullptr;
		std::set<TokenPtr> toksToRm;
		TokenPtr newOpTok = nullptr;

		auto it = toks.begin();
		while (it != toks.end()) {
			auto tok = (*it);
			const auto& op = (*it)->op;
			TokenPtr newtok = nullptr;
			bool isOp = (op != Operator::NON);
			if (!isOp) {	
				bool hasLD = it != std::prev(toks.end()) && (*std::next(it))->op != Operator::NON;
				bool hasRD = it != toks.begin() && (*std::prev(it))->op != Operator::NON;
				double ld = hasLD ? (*std::next(it))->depth : 0;
				double rd = hasRD ? (*std::prev(it))->depth : 0;
				if (ld < (*it)->depth && rd < (*it)->depth) {
					newtok = Token::create(Operator::NON, tok->val, tok->depth - 1);
					it = toks.erase(it);
					reduced = true;
				}
			}
			if (newtok) {
				if (toks.size())
					it = toks.insert(it, newtok);
				else
					toks.push_back(newtok);
			}
			if (it != toks.end())
				++it;
		}
		it = toks.begin();
		while (it != toks.end()) {
			auto tok = (*it);
			const auto& op = (*it)->op;
			bool isOp = (op != Operator::NON);
			if (isOp) {	
				bool hasRV = it != std::prev(toks.end()) && (*std::next(it))->op == Operator::NON;
				bool hasLV = it != toks.begin() && (*std::prev(it))->op == Operator::NON;
				bool isUl = operatorUnaryLeft(op) && !hasLV;
				bool isUr = operatorUnaryRight(op);
				double lv = hasLV? (*std::prev(it))->val : 0;
				double rv = hasRV ? (*std::next(it))->val : 0;
				bool dOkL = (!hasRV || (*std::next(it))->depth == (*it)->depth);
				bool dOkR = (!hasLV || (*std::prev(it))->depth == (*it)->depth);
				bool reducedNow = false;
				std::set<TokenPtr> toksToRm2;
				if (isUr && hasLV && dOkL) {
					toksToRm2.insert(*std::prev(it));
					toksToRm2.insert(tok);
					reducedNow = true;
				} else if (isUl && hasRV && dOkR) {
					toksToRm2.insert(tok);
					toksToRm2.insert(*std::next(it));
					reducedNow = true;
				} else if (hasLV && hasRV && dOkL && dOkR) {
					toksToRm2.insert(*std::prev(it));
					toksToRm2.insert(tok);
					toksToRm2.insert(*std::next(it));
					reducedNow = true;
				}
				if (reducedNow) {
					int p = tok->priority();
					if (maxP < p) {
						maxP = p;
						maxPtok = tok;
						newOpTok = Token::create(Operator::NON, tok->evaluate(lv, rv), tok->depth);
						toksToRm = toksToRm2;
					}
				}
			}
			if (it != toks.end())
				++it;
		}
		if (maxPtok) {
			auto it = toks.end();
			for (auto& ttr : toksToRm)
				it = toks.erase(std::find(toks.begin(), toks.end(), ttr));
			toks.insert(it, newOpTok);
			reduced = true;
		}
	}
	if (toks.size() == 0) {
		err = "EXPR ERROR: EMPTY EXPR";
		return NAN;
	} else if (toks.size() > 1) {
		err = "EXPR ERROR: BAD SYNTAX";
		return NAN;
	} else {
		return toks.front()->val;
	}
}

int main(int argc, char *argv[]) {

	std::string filename = argv[0];

	auto exprStr = extractFilenameExp(filename);


	std::string err;
	double result = evaluateExpr(exprStr, err);

	bool ok = (err.length() == 0);

	std::string title = exprStr + " =";
	std::string text = ok ? std::to_string(result) : "ERR";

	InitWindow(TXT_SZ, TXT_SZ, title.c_str());

	int w = MeasureText(text.c_str(), TXT_SZ);

	SetWindowSize(w, TXT_SZ);

	while (!WindowShouldClose()) {
		BeginDrawing();
		ClearBackground(BLACK);
		DrawText(text.c_str(), 0, 0, TXT_SZ, WHITE);
		EndDrawing();
	}

	CloseWindow();

    return 0;
}