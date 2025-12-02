import "ifj25" for Ifj
class Program {
    static main() {
    var a
    a = 5

    if( a is num ) {
        a = 2
    } else {
        a = 1
    }

    __d = Ifj.write(a)
    }
}