import "ifj25" for Ifj
class Program {
    static main() {
        // error: after { must be eol
        if (1 < 2) { var x = 1
        } else {
        }
    }
}