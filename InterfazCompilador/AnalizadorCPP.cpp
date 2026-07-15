#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <sstream>
#include <cctype>
#include <map>

using namespace std;

// --- DEFINICION DE TOKENS (NUEVOS TOKENS AGREGADOS PARA 100%) ---
enum TipoToken {
    T_RESERVADA, T_TIPO_DATO, T_ID, T_ASSIGN, T_NUM, T_CADENA, T_OP, T_OP_RELACIONAL, T_PUNTO_COMA,
    T_LLAVE_ABRE, T_LLAVE_CIERRA, T_PAREN_ABRE, T_PAREN_CIERRA, T_CORCHETE_ABRE, T_CORCHETE_CIERRA, T_PUNTO,
    T_INC, T_DEC, // Tokens para ++ y --
    T_UNKNOWN, T_EOF
};

struct Token {
    TipoToken tipo;
    string lexema;
    int linea;
    Token(TipoToken t, string l, int lin) : tipo(t), lexema(l), linea(lin) {}
};

// --- MOTOR DEL COMPILADOR 100% ---
class CompilerCore {
public:
    vector<Token> tokens;
    string log;
    bool hayErroresSintacticos = false;
    bool hayErroresSemanticos = false;
    map<string, string> tablaSimbolos;

    // ==========================================
    // FASE 1: ANALISIS LEXICO
    // ==========================================
    void LexicalAnalysis(const string& input) {
        log += "--- FASE 1: ANALISIS LEXICO ---\n";
        int i = 0;
        int lineaActual = 1;

        while (i < input.length()) {
            char c = input[i];

            if (c == '\n') { lineaActual++; i++; continue; }
            if (isspace(c) || c == '\r') { i++; continue; }

            // Ignorar comentarios
            if (c == '/' && i + 1 < input.length() && input[i+1] == '/') {
                while (i < input.length() && input[i] != '\n') i++;
                continue;
            }

            if (isalpha(c)) {
                string id = "";
                while (i < input.length() && (isalnum(input[i]) || input[i] == '_')) id += input[i++];
                
                if (id == "int" || id == "String" || id == "double" || id == "boolean") {
                    tokens.push_back(Token(T_TIPO_DATO, id, lineaActual));
                    log += "[Lexico] Tipo de dato: " + id + "\n";
                } else if (id == "class" || id == "public" || id == "static" || id == "void" || id == "main" || 
                           id == "System" || id == "if" || id == "else" || id == "while" || id == "for") {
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
                while (i < input.length() && (isdigit(input[i]) || input[i] == '.')) num += input[i++];
                tokens.push_back(Token(T_NUM, num, lineaActual));
                log += "[Lexico] Numero: " + num + "\n";
                continue;
            }

            if (c == '"') {
                string cadena = "\"";
                i++;
                while (i < input.length() && input[i] != '"') cadena += input[i++];
                if (i < input.length()) cadena += input[i++];
                tokens.push_back(Token(T_CADENA, cadena, lineaActual));
                log += "[Lexico] Cadena: " + cadena + "\n";
                continue;
            }

            // Operadores de Incremento y Decremento (++ y --)
            if (c == '+' && i + 1 < input.length() && input[i+1] == '+') {
                tokens.push_back(Token(T_INC, "++", lineaActual));
                log += "[Lexico] Incremento: ++\n";
                i += 2; continue;
            }
            if (c == '-' && i + 1 < input.length() && input[i+1] == '-') {
                tokens.push_back(Token(T_DEC, "--", lineaActual));
                log += "[Lexico] Decremento: --\n";
                i += 2; continue;
            }

            if ((c == '=' || c == '!' || c == '<' || c == '>') && i + 1 < input.length() && input[i+1] == '=') {
                tokens.push_back(Token(T_OP_RELACIONAL, string(1, c) + "=", lineaActual));
                log += "[Lexico] Op Relacional: " + string(1, c) + "=\n";
                i += 2; continue;
            }

            if (c == '=') { tokens.push_back(Token(T_ASSIGN, "=", lineaActual)); log += "[Lexico] Asignacion: =\n"; i++; continue; }
            if (c == '<' || c == '>') { tokens.push_back(Token(T_OP_RELACIONAL, string(1, c), lineaActual)); log += "[Lexico] Op Relacional: " + string(1, c) + "\n"; i++; continue; }
            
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

    // ==========================================
    // FASES 2 y 3: ANALISIS SINTACTICO Y SEMANTICO
    // ==========================================
    int pos = 0;
    Token Actual() { return pos < tokens.size() ? tokens[pos] : tokens.back(); }
    void Avanzar() { if (pos < tokens.size() - 1) pos++; }
    
    bool HacerMatch(TipoToken tipo, string lexema = "") {
        if (Actual().tipo == tipo && (lexema == "" || Actual().lexema == lexema)) { Avanzar(); return true; } return false;
    }
    
    void Esperar(TipoToken tipo, string lexema, string mensaje = "") {
        if (!HacerMatch(tipo, lexema)) {
            hayErroresSintacticos = true;
            log += "[Sintactico] ERROR Linea " + to_string(Actual().linea) + ": Se esperaba '" + (lexema != "" ? lexema : "Token") + "'. " + mensaje + "\n";
            Avanzar(); 
        }
    }

    void ParseClase() {
        HacerMatch(T_RESERVADA, "public"); Esperar(T_RESERVADA, "class", "");
        Esperar(T_ID, "", ""); Esperar(T_LLAVE_ABRE, "{", "");
        ParseMain(); Esperar(T_LLAVE_CIERRA, "}", "");
    }

    void ParseMain() {
        Esperar(T_RESERVADA, "public", ""); Esperar(T_RESERVADA, "static", ""); Esperar(T_RESERVADA, "void", ""); Esperar(T_RESERVADA, "main", "");
        Esperar(T_PAREN_ABRE, "(", ""); Esperar(T_TIPO_DATO, "String", ""); Esperar(T_CORCHETE_ABRE, "[", ""); Esperar(T_CORCHETE_CIERRA, "]", "");
        Esperar(T_ID, "args", ""); Esperar(T_PAREN_CIERRA, ")", "");
        ParseBloque(); 
    }

    void ParseBloque() {
        Esperar(T_LLAVE_ABRE, "{", "");
        while (Actual().tipo != T_EOF && Actual().tipo != T_LLAVE_CIERRA) ParseSentencia();
        Esperar(T_LLAVE_CIERRA, "}", "");
    }

    void ParseSentencia() {
        if (Actual().tipo == T_TIPO_DATO) {
            string tipoDeclarado = Actual().lexema; Avanzar(); 
            string nombreVar = Actual().lexema; Esperar(T_ID, "", "");
            if (tablaSimbolos.count(nombreVar)) {
                hayErroresSemanticos = true; log += "[Semantico] ERROR Linea " + to_string(Actual().linea) + ": La variable '" + nombreVar + "' ya fue declarada.\n";
            } else {
                tablaSimbolos[nombreVar] = tipoDeclarado; log += "[Semantico] Variable registrada: " + nombreVar + " -> " + tipoDeclarado + "\n";
            }
            if (HacerMatch(T_ASSIGN, "=")) ParseExpresion();
            Esperar(T_PUNTO_COMA, ";", "");
        } 
        else if (Actual().tipo == T_ID) {
            string nombreVar = Actual().lexema; Avanzar(); 
            if (!tablaSimbolos.count(nombreVar)) {
                hayErroresSemanticos = true; log += "[Semantico] ERROR Linea " + to_string(Actual().linea) + ": La variable '" + nombreVar + "' no ha sido declarada.\n";
            }
            
            // Analizar si es x++; o x = 5;
            if (Actual().tipo == T_INC || Actual().tipo == T_DEC) {
                Avanzar(); Esperar(T_PUNTO_COMA, ";", "");
            } else {
                Esperar(T_ASSIGN, "=", ""); ParseExpresion(); Esperar(T_PUNTO_COMA, ";", "");
            }
        } 
        else if (Actual().lexema == "if") {
            Avanzar(); Esperar(T_PAREN_ABRE, "(", ""); ParseCondicion(); Esperar(T_PAREN_CIERRA, ")", ""); ParseBloque();
            if (Actual().lexema == "else") { Avanzar(); ParseBloque(); }
        }
        else if (Actual().lexema == "while") {
            Avanzar(); Esperar(T_PAREN_ABRE, "(", ""); ParseCondicion(); Esperar(T_PAREN_CIERRA, ")", ""); ParseBloque();
        }
        else if (Actual().lexema == "System") { 
            Avanzar(); Esperar(T_PUNTO, ".", ""); Esperar(T_ID, "out", ""); Esperar(T_PUNTO, ".", ""); Esperar(T_ID, "println", "");
            Esperar(T_PAREN_ABRE, "(", ""); ParseExpresion(); Esperar(T_PAREN_CIERRA, ")", ""); Esperar(T_PUNTO_COMA, ";", "");
        } else {
            hayErroresSintacticos = true; log += "[Sintactico] ERROR Linea " + to_string(Actual().linea) + ": Sentencia no reconocida ('" + Actual().lexema + "')\n"; Avanzar();
        }
    }

    void ParseCondicion() {
        ParseExpresion();
        if (Actual().tipo == T_OP_RELACIONAL) { Avanzar(); ParseExpresion(); }
    }

    void ParseExpresion() {
        if (Actual().tipo == T_ID || Actual().tipo == T_NUM || Actual().tipo == T_CADENA) {
            if (Actual().tipo == T_ID && !tablaSimbolos.count(Actual().lexema)) {
                hayErroresSemanticos = true; log += "[Semantico] ERROR Linea " + to_string(Actual().linea) + ": Uso de variable no declarada '" + Actual().lexema + "'.\n";
            }
            Avanzar();
            if (Actual().tipo == T_OP) { Avanzar(); ParseExpresion(); }
        } else {
            hayErroresSintacticos = true; log += "[Sintactico] ERROR Linea " + to_string(Actual().linea) + ": Expresion mal formada\n";
        }
    }

    void SyntacticAndSemanticAnalysis() {
        log += "--- FASE 2 y 3: ANALISIS SINTACTICO Y SEMANTICO ---\n";
        pos = 0;
        if (tokens.size() > 1) ParseClase();
        if (!hayErroresSintacticos && !hayErroresSemanticos) log += "[Compilador] OK: Sintaxis y Semantica validadas con exito.\n";
        else log += "\n[!] COMPILACION FALLIDA.\n";
    }

    // ==========================================
    // FASE 4: EJECUCION (MAQUINA VIRTUAL AL 100%)
    // ==========================================
    
    double GetValue(Token t, map<string, double>& memoria) {
        if (t.tipo == T_NUM) return stod(t.lexema);
        if (t.tipo == T_ID && memoria.count(t.lexema)) return memoria[t.lexema];
        return 0;
    }

    int FindClosingBrace(int startIndex) {
        int contadorLlaves = 1;
        for (int i = startIndex + 1; i < tokens.size(); i++) {
            if (tokens[i].tipo == T_LLAVE_ABRE) contadorLlaves++;
            if (tokens[i].tipo == T_LLAVE_CIERRA) contadorLlaves--;
            if (contadorLlaves == 0) return i; 
        }
        return tokens.size();
    }

    string Execute() {
        if (hayErroresSintacticos || hayErroresSemanticos) return "Errores de compilacion. Ejecucion abortada.";

        string output = "";
        map<string, double> varNumeros;
        map<string, string> varCadenas;
        map<int, int> loopBack; 

        int i = 0;
        while (i < tokens.size() && tokens[i].lexema != "main") i++;
        while (i < tokens.size() && tokens[i].lexema != "{") i++;
        if (i < tokens.size()) i++; 

        while (i < tokens.size()) {
            if (tokens[i].tipo == T_LLAVE_CIERRA && !loopBack.count(i)) { i++; continue; }
            if (tokens[i].tipo == T_LLAVE_CIERRA && loopBack.count(i)) { i = loopBack[i]; continue; }

            if (tokens[i].tipo == T_TIPO_DATO) i++; 
            
            // CASO A: INCREMENTO Y DECREMENTO (x++;)
            if (tokens[i].tipo == T_ID && i + 1 < tokens.size() && (tokens[i+1].tipo == T_INC || tokens[i+1].tipo == T_DEC)) {
                string varName = tokens[i].lexema;
                if (tokens[i+1].tipo == T_INC) varNumeros[varName]++;
                if (tokens[i+1].tipo == T_DEC) varNumeros[varName]--;
                i += 3; // Salta ID, ++ y ;
                continue;
            }

            // CASO B: ASIGNACIONES Y MULTIPLES OPERACIONES MATEMATICAS O CONCATENACION
            if (tokens[i].tipo == T_ID && i + 1 < tokens.size() && tokens[i+1].lexema == "=") {
                string varName = tokens[i].lexema;
                i += 2; 

                // Si detecta que es una operacion de String (Concatenacion)
                if (tokens[i].tipo == T_CADENA || (tokens[i].tipo == T_ID && varCadenas.count(tokens[i].lexema))) {
                    string resultStr = "";
                    while (i < tokens.size() && tokens[i].tipo != T_PUNTO_COMA) {
                        if (tokens[i].tipo == T_CADENA) {
                            string s = tokens[i].lexema;
                            resultStr += s.substr(1, s.size() - 2); // Quita comillas
                        } else if (tokens[i].tipo == T_ID) {
                            if (varCadenas.count(tokens[i].lexema)) {
                                string s = varCadenas[tokens[i].lexema];
                                resultStr += s.substr(1, s.size() - 2);
                            } else if (varNumeros.count(tokens[i].lexema)) {
                                string s = to_string(varNumeros[tokens[i].lexema]);
                                s.erase(s.find_last_not_of('0') + 1, string::npos); if (s.back() == '.') s.pop_back();
                                resultStr += s; // Une el numero al texto
                            }
                        }
                        i++;
                        if (tokens[i].tipo == T_OP && tokens[i].lexema == "+") i++; // Salta el '+'
                    }
                    varCadenas[varName] = "\"" + resultStr + "\"";
                    if (tokens[i].tipo == T_PUNTO_COMA) i++;
                    continue;
                }

                // Si es Matemática Pura de Multiples operandos
                double valorNum = GetValue(tokens[i], varNumeros); i++;
                while (i < tokens.size() && tokens[i].tipo == T_OP) {
                    string op = tokens[i].lexema; i++;
                    double val2 = GetValue(tokens[i], varNumeros); i++;
                    
                    // RUNTIME EXCEPTION: Division por cero
                    if (op == "/" && val2 == 0) {
                        output += "\nException in thread \"main\" java.lang.ArithmeticException: / by zero\n";
                        output += "\tat Ejecucion.evaluarLinea(CompiladorCore:100)\n";
                        return output; // Aborta programa violentamente
                    }

                    if (op == "+") valorNum += val2;
                    else if (op == "-") valorNum -= val2;
                    else if (op == "*") valorNum *= val2;
                    else if (op == "/") valorNum /= val2;
                }
                varNumeros[varName] = valorNum;
                if (tokens[i].tipo == T_PUNTO_COMA) i++;
                continue;
            }

            // CASO C: IMPRESION Y CONCATENACION DIRECTA (System.out.println)
            if (tokens[i].lexema == "System" && i + 6 < tokens.size() && tokens[i+4].lexema == "println") {
                i += 6; 
                string toPrint = "";
                
                while (i < tokens.size() && tokens[i].lexema != ")") {
                    if (tokens[i].tipo == T_CADENA) {
                        string s = tokens[i].lexema;
                        toPrint += s.substr(1, s.size() - 2);
                    } else if (tokens[i].tipo == T_ID) {
                        if (varNumeros.count(tokens[i].lexema)) {
                            string s = to_string(varNumeros[tokens[i].lexema]);
                            s.erase(s.find_last_not_of('0') + 1, string::npos); 
                            if (s.back() == '.') s.pop_back();
                            toPrint += s;
                        } else if (varCadenas.count(tokens[i].lexema)) {
                            string s = varCadenas[tokens[i].lexema];
                            toPrint += s.substr(1, s.size() - 2);
                        }
                    }
                    i++;
                    if (tokens[i].tipo == T_OP && tokens[i].lexema == "+") i++; // Permite imprimir "Texto " + variable
                }
                output += toPrint + "\n";
                i += 2; // Salta ) y ;
                continue;
            }

            // CASO D: CONTROL DE FLUJO (IF y WHILE)
            if (tokens[i].lexema == "if" || tokens[i].lexema == "while") {
                bool isWhile = (tokens[i].lexema == "while");
                int startTokenIndex = i; 
                i += 2; 
                
                double val1 = GetValue(tokens[i], varNumeros); i++;
                string op = tokens[i].lexema; i++;
                double val2 = GetValue(tokens[i], varNumeros); i++;
                i += 2; 

                bool condition = false;
                if (op == "==") condition = (val1 == val2);
                else if (op == "!=") condition = (val1 != val2);
                else if (op == "<") condition = (val1 < val2);
                else if (op == ">") condition = (val1 > val2);
                else if (op == "<=") condition = (val1 <= val2);
                else if (op == ">=") condition = (val1 >= val2);

                int closingBraceIndex = FindClosingBrace(i - 1); 

                if (condition) {
                    if (isWhile) loopBack[closingBraceIndex] = startTokenIndex;
                } else {
                    i = closingBraceIndex + 1; 
                    if (!isWhile && i < tokens.size() && tokens[i].lexema == "else") {
                        i += 2; 
                    }
                }
                continue;
            }

            if (tokens[i].lexema == "else") {
                int closingBrace = FindClosingBrace(i + 1); 
                i = closingBrace + 1; 
                continue;
            }

            i++; 
        }

        return output;
    }
};

// ==========================================
// PUNTO DE ENTRADA (CLI)
// ==========================================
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
        compiler.SyntacticAndSemanticAnalysis();
    }

    if (modoEjecucion) {
        cout << compiler.Execute();
    } else {
        cout << compiler.log;
    }

    return 0;
}