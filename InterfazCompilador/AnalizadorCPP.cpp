#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <sstream>
#include <cctype>
#include <map>

using namespace std;

// --- DEFINICION DE TOKENS ---
enum TipoToken {
    T_RESERVADA, T_TIPO_DATO, T_ID, T_ASSIGN, T_NUM, T_CADENA, T_OP, T_OP_RELACIONAL, T_PUNTO_COMA,
    T_LLAVE_ABRE, T_LLAVE_CIERRA, T_PAREN_ABRE, T_PAREN_CIERRA, T_CORCHETE_ABRE, T_CORCHETE_CIERRA, T_PUNTO,
    T_UNKNOWN, T_EOF
};

struct Token {
    TipoToken tipo;
    string lexema;
    int linea;
    Token(TipoToken t, string l, int lin) : tipo(t), lexema(l), linea(lin) {}
};

// --- MOTOR DEL COMPILADOR ---
class CompilerCore {
public:
    vector<Token> tokens;
    string log;
    bool hayErroresSintacticos = false;
    bool hayErroresSemanticos = false;

    // Tabla de símbolos para el Análisis Semántico (Nombre Variable -> Tipo)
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

            // [NUEVO REPARO]: Ignorar comentarios de una linea (//)
            if (c == '/' && i + 1 < input.length() && input[i+1] == '/') {
                while (i < input.length() && input[i] != '\n') {
                    i++;
                }
                continue; // Al encontrar el salto de línea, vuelve a evaluar el ciclo
            }

            // Identificadores y Palabras Reservadas
            if (isalpha(c)) {
                string id = "";
                while (i < input.length() && (isalnum(input[i]) || input[i] == '_')) {
                    id += input[i++];
                }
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

            // Numeros
            if (isdigit(c)) {
                string num = "";
                while (i < input.length() && (isdigit(input[i]) || input[i] == '.')) {
                    num += input[i++];
                }
                tokens.push_back(Token(T_NUM, num, lineaActual));
                log += "[Lexico] Numero: " + num + "\n";
                continue;
            }

            // Cadenas de Texto
            if (c == '"') {
                string cadena = "\"";
                i++;
                while (i < input.length() && input[i] != '"') { cadena += input[i++]; }
                if (i < input.length()) { cadena += input[i++]; }
                tokens.push_back(Token(T_CADENA, cadena, lineaActual));
                log += "[Lexico] Cadena: " + cadena + "\n";
                continue;
            }

            // Operadores Relacionales compuestos (==, !=, <=, >=)
            if ((c == '=' || c == '!' || c == '<' || c == '>') && i + 1 < input.length() && input[i+1] == '=') {
                tokens.push_back(Token(T_OP_RELACIONAL, string(1, c) + "=", lineaActual));
                log += "[Lexico] Op Relacional: " + string(1, c) + "=\n";
                i += 2; continue;
            }

            // Operador de Asignacion y Relacionales simples (<, >)
            if (c == '=') { tokens.push_back(Token(T_ASSIGN, "=", lineaActual)); log += "[Lexico] Asignacion: =\n"; i++; continue; }
            if (c == '<' || c == '>') { tokens.push_back(Token(T_OP_RELACIONAL, string(1, c), lineaActual)); log += "[Lexico] Op Relacional: " + string(1, c) + "\n"; i++; continue; }
            
            // Delimitadores y Puntuacion
            if (c == ';') { tokens.push_back(Token(T_PUNTO_COMA, ";", lineaActual)); log += "[Lexico] Fin sentencia: ;\n"; i++; continue; }
            if (c == '.') { tokens.push_back(Token(T_PUNTO, ".", lineaActual)); log += "[Lexico] Punto: .\n"; i++; continue; }
            if (c == '{') { tokens.push_back(Token(T_LLAVE_ABRE, "{", lineaActual)); log += "[Lexico] Delimitador: {\n"; i++; continue; }
            if (c == '}') { tokens.push_back(Token(T_LLAVE_CIERRA, "}", lineaActual)); log += "[Lexico] Delimitador: }\n"; i++; continue; }
            if (c == '(') { tokens.push_back(Token(T_PAREN_ABRE, "(", lineaActual)); log += "[Lexico] Delimitador: (\n"; i++; continue; }
            if (c == ')') { tokens.push_back(Token(T_PAREN_CIERRA, ")", lineaActual)); log += "[Lexico] Delimitador: )\n"; i++; continue; }
            if (c == '[') { tokens.push_back(Token(T_CORCHETE_ABRE, "[", lineaActual)); log += "[Lexico] Delimitador: [\n"; i++; continue; }
            if (c == ']') { tokens.push_back(Token(T_CORCHETE_CIERRA, "]", lineaActual)); log += "[Lexico] Delimitador: ]\n"; i++; continue; }

            // Operadores Aritmeticos
            if (c == '+' || c == '-' || c == '*' || c == '/') {
                tokens.push_back(Token(T_OP, string(1, c), lineaActual));
                log += "[Lexico] Operador: " + string(1, c) + "\n"; i++; continue;
            }

            // Simbolo Desconocido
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
        if (Actual().tipo == tipo && (lexema == "" || Actual().lexema == lexema)) {
            Avanzar();
            return true;
        }
        return false;
    }

    void Esperar(TipoToken tipo, string lexema, string mensaje = "") {
        if (!HacerMatch(tipo, lexema)) {
            hayErroresSintacticos = true;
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
        ParseBloque(); 
    }

    void ParseBloque() {
        Esperar(T_LLAVE_ABRE, "{", "Se esperaba '{' al inicio del bloque");
        while (Actual().tipo != T_EOF && Actual().tipo != T_LLAVE_CIERRA) {
            ParseSentencia();
        }
        Esperar(T_LLAVE_CIERRA, "}", "Se esperaba '}' para cerrar el bloque");
    }

    void ParseSentencia() {
        if (Actual().tipo == T_TIPO_DATO) {
            string tipoDeclarado = Actual().lexema;
            Avanzar(); 
            string nombreVar = Actual().lexema;
            Esperar(T_ID, "", "Falta nombre de la variable");
            
            if (tablaSimbolos.count(nombreVar)) {
                hayErroresSemanticos = true;
                log += "[Semantico] ERROR Linea " + to_string(Actual().linea) + ": La variable '" + nombreVar + "' ya fue declarada.\n";
            } else {
                tablaSimbolos[nombreVar] = tipoDeclarado;
                log += "[Semantico] Variable registrada: " + nombreVar + " -> " + tipoDeclarado + "\n";
            }

            if (HacerMatch(T_ASSIGN, "=")) { ParseExpresion(); }
            Esperar(T_PUNTO_COMA, ";", "Falta punto y coma");
        } 
        else if (Actual().tipo == T_ID) {
            string nombreVar = Actual().lexema;
            Avanzar(); 

            if (!tablaSimbolos.count(nombreVar)) {
                hayErroresSemanticos = true;
                log += "[Semantico] ERROR Linea " + to_string(Actual().linea) + ": La variable '" + nombreVar + "' no ha sido declarada.\n";
            }

            Esperar(T_ASSIGN, "=", "Se esperaba '='");
            ParseExpresion();
            Esperar(T_PUNTO_COMA, ";", "Falta punto y coma");
        } 
        else if (Actual().lexema == "if") {
            Avanzar();
            Esperar(T_PAREN_ABRE, "(", "");
            ParseCondicion();
            Esperar(T_PAREN_CIERRA, ")", "");
            ParseBloque();
            if (Actual().lexema == "else") {
                Avanzar();
                ParseBloque();
            }
        }
        else if (Actual().lexema == "while") {
            Avanzar();
            Esperar(T_PAREN_ABRE, "(", "");
            ParseCondicion();
            Esperar(T_PAREN_CIERRA, ")", "");
            ParseBloque();
        }
        else if (Actual().lexema == "System") { 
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
            hayErroresSintacticos = true;
            log += "[Sintactico] ERROR Linea " + to_string(Actual().linea) + ": Sentencia no reconocida ('" + Actual().lexema + "')\n";
            Avanzar();
        }
    }

    void ParseCondicion() {
        ParseExpresion();
        if (Actual().tipo == T_OP_RELACIONAL) {
            Avanzar();
            ParseExpresion();
        }
    }

    void ParseExpresion() {
        if (Actual().tipo == T_ID || Actual().tipo == T_NUM || Actual().tipo == T_CADENA) {
            if (Actual().tipo == T_ID && !tablaSimbolos.count(Actual().lexema)) {
                hayErroresSemanticos = true;
                log += "[Semantico] ERROR Linea " + to_string(Actual().linea) + ": Uso de variable no declarada '" + Actual().lexema + "'.\n";
            }

            Avanzar();
            if (Actual().tipo == T_OP) {
                Avanzar();
                ParseExpresion(); 
            }
        } else {
            hayErroresSintacticos = true;
            log += "[Sintactico] ERROR Linea " + to_string(Actual().linea) + ": Expresion mal formada\n";
        }
    }

    void SyntacticAndSemanticAnalysis() {
        log += "--- FASE 2 y 3: ANALISIS SINTACTICO Y SEMANTICO ---\n";
        pos = 0;
        if (tokens.size() > 1) ParseClase();
        
        if (!hayErroresSintacticos && !hayErroresSemanticos) {
            log += "[Compilador] OK: Sintaxis y Semantica validadas con exito.\n";
        } else {
            log += "\n[!] COMPILACION FALLIDA.\n";
        }
    }

    // ==========================================
    // SIMULACION DE EJECUCION (INTERPRETE BASICO)
    // ==========================================
    string Execute() {
        if (hayErroresSintacticos || hayErroresSemanticos) {
            return "No se puede ejecutar debido a errores en la compilacion.\nRevise la consola de Analisis.";
        }
        
        string output = "";
        map<string, double> varNumeros;
        map<string, string> varCadenas;

        for (int i = 0; i < tokens.size(); i++) {
            
            // Lógica de Asignación y Operaciones Matemáticas
            if (tokens[i].tipo == T_ID && i + 1 < tokens.size() && tokens[i+1].lexema == "=") {
                string nombreVar = tokens[i].lexema;
                i += 2; 
                
                double valorNum = 0;
                bool esNumero = false;

                if (tokens[i].tipo == T_NUM) {
                    valorNum = stod(tokens[i].lexema);
                    esNumero = true;
                } else if (tokens[i].tipo == T_ID && varNumeros.count(tokens[i].lexema)) {
                    valorNum = varNumeros[tokens[i].lexema];
                    esNumero = true;
                } else if (tokens[i].tipo == T_CADENA) {
                    varCadenas[nombreVar] = tokens[i].lexema;
                }

                if (esNumero) {
                    if (i + 2 < tokens.size() && tokens[i+1].tipo == T_OP) {
                        double valor2 = 0;
                        if (tokens[i+2].tipo == T_NUM) valor2 = stod(tokens[i+2].lexema);
                        else if (tokens[i+2].tipo == T_ID && varNumeros.count(tokens[i+2].lexema)) valor2 = varNumeros[tokens[i+2].lexema];

                        string op = tokens[i+1].lexema;
                        if (op == "+") valorNum += valor2;
                        else if (op == "-") valorNum -= valor2;
                        else if (op == "*") valorNum *= valor2;
                        else if (op == "/") valorNum /= valor2;
                        i += 2; 
                    }
                    varNumeros[nombreVar] = valorNum;
                }
            }

            // Lógica de Impresión en Consola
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

// ==========================================
// PUNTO DE ENTRADA (CLI)
// ==========================================
int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Error: No se envio archivo a compilar.\n";
        return 1;
    }

    bool modoEjecucion = false;
    if (argc >= 3 && string(argv[2]) == "--ejecutar") {
        modoEjecucion = true;
    }

    ifstream file(argv[1]);
    if (!file.is_open()) {
        cout << "Error: No se pudo abrir el archivo temp " << argv[1] << "\n";
        return 1;
    }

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