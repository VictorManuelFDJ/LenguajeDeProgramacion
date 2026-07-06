#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <sstream>
#include <cctype>
#include <map>

using namespace std;

enum TipoToken {
    T_RESERVADA, T_TIPO_DATO, T_ID, T_ASSIGN, T_NUM, T_CADENA, T_OP, T_PUNTO_COMA,
    T_LLAVE_ABRE, T_LLAVE_CIERRA, T_PAREN_ABRE, T_PAREN_CIERRA, T_CORCHETE_ABRE, T_CORCHETE_CIERRA, T_PUNTO,
    T_UNKNOWN, T_EOF
};

struct Token {
    TipoToken tipo;
    string lexema;
    int linea;
    Token(TipoToken t, string l, int lin) : tipo(t), lexema(l), linea(lin) {}
};

class CompilerCore {
public:
    vector<Token> tokens;
    string log;
    bool hayErrores = false;

    // --- 1. ANALISIS LEXICO ---
    void LexicalAnalysis(const string& input) {
        log += "--- FASE 1: ANALISIS LEXICO ---\n";
        int i = 0;
        int lineaActual = 1;

        while (i < input.length()) {
            char c = input[i];

            if (c == '\n') { lineaActual++; i++; continue; }
            if (isspace(c) || c == '\r') { i++; continue; }

            if (isalpha(c)) {
                string id = "";
                while (i < input.length() && (isalnum(input[i]) || input[i] == '_')) {
                    id += input[i++];
                }
                if (id == "int" || id == "String" || id == "double" || id == "boolean") {
                    tokens.push_back(Token(T_TIPO_DATO, id, lineaActual));
                    log += "[Lexico] Tipo de dato: " + id + "\n";
                } else if (id == "class" || id == "public" || id == "static" || id == "void" || id == "main" || id == "System") {
                    tokens.push_back(Token(T_RESERVADA, id, lineaActual));
                    log += "[Lexico] Reservada: " + id + "\n";
                } else {
                    tokens.push_back(Token(T_ID, id, lineaActual));
                    log += "[Lexico] Identificador: " + id + "\n";
                }
                continue;
            }

            if (isdigit(c)) {
                string num = "";
                while (i < input.length() && (isdigit(input[i]) || input[i] == '.')) {
                    num += input[i++];
                }
                tokens.push_back(Token(T_NUM, num, lineaActual));
                log += "[Lexico] Numero: " + num + "\n";
                continue;
            }

            if (c == '"') {
                string cadena = "\"";
                i++;
                while (i < input.length() && input[i] != '"') { cadena += input[i++]; }
                if (i < input.length()) { cadena += input[i++]; }
                tokens.push_back(Token(T_CADENA, cadena, lineaActual));
                log += "[Lexico] Cadena: " + cadena + "\n";
                continue;
            }

            if (c == '=') { tokens.push_back(Token(T_ASSIGN, "=", lineaActual)); log += "[Lexico] Asignacion: =\n"; i++; continue; }
            if (c == ';') { tokens.push_back(Token(T_PUNTO_COMA, ";", lineaActual)); log += "[Lexico] Fin sentencia: ;\n"; i++; continue; }
            if (c == '.') { tokens.push_back(Token(T_PUNTO, ".", lineaActual)); log += "[Lexico] Punto: .\n"; i++; continue; }
            if (c == '{') { tokens.push_back(Token(T_LLAVE_ABRE, "{", lineaActual)); log += "[Lexico] Delimitador: {\n"; i++; continue; }
            if (c == '}') { tokens.push_back(Token(T_LLAVE_CIERRA, "}", lineaActual)); log += "[Lexico] Delimitador: }\n"; i++; continue; }
            if (c == '(') { tokens.push_back(Token(T_PAREN_ABRE, "(", lineaActual)); log += "[Lexico] Delimitador: (\n"; i++; continue; }
            if (c == ')') { tokens.push_back(Token(T_PAREN_CIERRA, ")", lineaActual)); log += "[Lexico] Delimitador: )\n"; i++; continue; }
            if (c == '[') { tokens.push_back(Token(T_CORCHETE_ABRE, "[", lineaActual)); log += "[Lexico] Delimitador: [\n"; i++; continue; }
            if (c == ']') { tokens.push_back(Token(T_CORCHETE_CIERRA, "]", lineaActual)); log += "[Lexico] Delimitador: ]\n"; i++; continue; }

            if (c == '+' || c == '-' || c == '*' || c == '/') {
                tokens.push_back(Token(T_OP, string(1, c), lineaActual));
                log += "[Lexico] Operador: " + string(1, c) + "\n"; i++; continue;
            }

            log += "[Lexico] ERROR: Simbolo no reconocido -> '" + string(1, c) + "' en linea " + to_string(lineaActual) + "\n";
            tokens.push_back(Token(T_UNKNOWN, string(1, c), lineaActual));
            i++;
        }
        tokens.push_back(Token(T_EOF, "", lineaActual));
        log += "\n";
    }

    // --- 2. ANALISIS SINTACTICO ---
    int pos = 0;
    Token Actual() { return pos < tokens.size() ? tokens[pos] : tokens.back(); }
    void Avanzar() { if (pos < tokens.size() - 1) pos++; }

    bool HacerMatch(TipoToken tipo, string lexema = "") {
        if (Actual().tipo == tipo && (lexema == "" || Actual().lexema == lexema)) {
            Avanzar();
            return true;
        }
        return false;
    }

    void Esperar(TipoToken tipo, string lexema, string mensaje = "") {
        if (!HacerMatch(tipo, lexema)) {
            hayErrores = true;
            log += "[Sintactico] ERROR Linea " + to_string(Actual().linea) + ": Se esperaba '" + (lexema != "" ? lexema : "Token") + "'. " + mensaje + "\n";
            Avanzar(); 
        }
    }

    void ParseClase() {
        HacerMatch(T_RESERVADA, "public"); 
        Esperar(T_RESERVADA, "class", "Toda estructura debe ser una clase");
        Esperar(T_ID, "", "Falta el nombre de la clase");
        Esperar(T_LLAVE_ABRE, "{", "Se esperaba '{'");
        ParseMain();
        Esperar(T_LLAVE_CIERRA, "}", "Se esperaba '}'");
    }

    void ParseMain() {
        Esperar(T_RESERVADA, "public", "");
        Esperar(T_RESERVADA, "static", "");
        Esperar(T_RESERVADA, "void", "");
        Esperar(T_RESERVADA, "main", "");
        Esperar(T_PAREN_ABRE, "(", "");
        Esperar(T_TIPO_DATO, "String", "");
        Esperar(T_CORCHETE_ABRE, "[", "");
        Esperar(T_CORCHETE_CIERRA, "]", "");
        Esperar(T_ID, "args", "");
        Esperar(T_PAREN_CIERRA, ")", "");
        Esperar(T_LLAVE_ABRE, "{", "Se esperaba '{' para el main");

        while (Actual().tipo != T_EOF && Actual().tipo != T_LLAVE_CIERRA) {
            ParseSentencia();
        }
        Esperar(T_LLAVE_CIERRA, "}", "Se esperaba '}' para cerrar el main");
    }

    void ParseSentencia() {
        if (Actual().tipo == T_TIPO_DATO) {
            Avanzar(); 
            Esperar(T_ID, "", "Falta nombre de la variable");
            if (HacerMatch(T_ASSIGN, "=")) { ParseExpresion(); }
            Esperar(T_PUNTO_COMA, ";", "Falta punto y coma");
        } else if (Actual().tipo == T_ID) {
            Avanzar(); 
            Esperar(T_ASSIGN, "=", "Se esperaba '='");
            ParseExpresion();
            Esperar(T_PUNTO_COMA, ";", "Falta punto y coma");
        } else if (Actual().lexema == "System") { // Analizar System.out.println
            Avanzar();
            Esperar(T_PUNTO, ".", "");
            Esperar(T_ID, "out", "");
            Esperar(T_PUNTO, ".", "");
            Esperar(T_ID, "println", "O 'print'");
            Esperar(T_PAREN_ABRE, "(", "");
            ParseExpresion();
            Esperar(T_PAREN_CIERRA, ")", "");
            Esperar(T_PUNTO_COMA, ";", "");
        } else {
            hayErrores = true;
            log += "[Sintactico] ERROR Linea " + to_string(Actual().linea) + ": Sentencia no reconocida\n";
            Avanzar();
        }
    }

    void ParseExpresion() {
        if (Actual().tipo == T_ID || Actual().tipo == T_NUM || Actual().tipo == T_CADENA) {
            Avanzar();
            if (Actual().tipo == T_OP) {
                Avanzar();
                ParseExpresion(); 
            }
        } else {
            hayErrores = true;
            log += "[Sintactico] ERROR Linea " + to_string(Actual().linea) + ": Expresion mal formada\n";
        }
    }

    void SyntacticAnalysis() {
        log += "--- FASE 2: ANALISIS SINTACTICO ---\n";
        pos = 0;
        if (tokens.size() > 1) ParseClase();
        if (!hayErrores) log += "[Sintactico] OK: Sintaxis comprobada con exito.\n";
        else log += "\n[!] COMPILACION FALLIDA.\n";
    }

    
    string Execute() {
        if (hayErrores) return "No se puede ejecutar debido a errores en el codigo (revisa la Compilacion).";
        
        string output = "";
        map<string, double> varNumeros;
        map<string, string> varCadenas;

        for (int i = 0; i < tokens.size(); i++) {
            

            if (tokens[i].tipo == T_ID && i + 1 < tokens.size() && tokens[i+1].lexema == "=") {
                string nombreVar = tokens[i].lexema;
                i += 2; 
                
                if (tokens[i].tipo == T_NUM) {
                    double valor = stod(tokens[i].lexema);

                    if (i + 2 < tokens.size() && tokens[i+1].tipo == T_OP && tokens[i+2].tipo == T_NUM) {
                        double valor2 = stod(tokens[i+2].lexema);
                        string op = tokens[i+1].lexema;
                        if (op == "+") valor += valor2;
                        else if (op == "-") valor -= valor2;
                        else if (op == "*") valor *= valor2;
                        else if (op == "/") valor /= valor2;
                        i += 2; 
                    }
                    varNumeros[nombreVar] = valor;
                } 
                else if (tokens[i].tipo == T_CADENA) {
                    varCadenas[nombreVar] = tokens[i].lexema;
                }
            }


            if (tokens[i].lexema == "System" && i + 6 < tokens.size() && tokens[i+2].lexema == "out" && tokens[i+4].lexema == "println") {
                i += 6; 
                string toPrint = "";
                
                if (tokens[i].tipo == T_CADENA) {
                    toPrint = tokens[i].lexema;
                    if (toPrint.size() >= 2) toPrint = toPrint.substr(1, toPrint.size() - 2);
                } 
                else if (tokens[i].tipo == T_ID) {
                    string idToPrint = tokens[i].lexema;
                    if (varNumeros.count(idToPrint)) {
                        toPrint = to_string(varNumeros[idToPrint]);
                        toPrint.erase(toPrint.find_last_not_of('0') + 1, string::npos); 
                        if (toPrint.back() == '.') toPrint.pop_back();
                    } 
                    else if (varCadenas.count(idToPrint)) {
                        toPrint = varCadenas[idToPrint];
                        if (toPrint.size() >= 2) toPrint = toPrint.substr(1, toPrint.size() - 2);
                    }
                }
                output += toPrint + "\n";
            }
        }
        return output;
    }
};

int main(int argc, char* argv[]) {
    if (argc < 2) return 1;

    bool modoEjecucion = false;
    if (argc >= 3 && string(argv[2]) == "--ejecutar") {
        modoEjecucion = true;
    }

    ifstream file(argv[1]);
    stringstream buffer;
    buffer << file.rdbuf();
    string input = buffer.str();
    file.close();

    CompilerCore compiler;
    compiler.LexicalAnalysis(input);
    if(compiler.tokens.size() > 1) {
        compiler.SyntacticAnalysis();
    }

    if (modoEjecucion) {
        cout << compiler.Execute();
    } else {
        cout << compiler.log;
    }

    return 0;
}