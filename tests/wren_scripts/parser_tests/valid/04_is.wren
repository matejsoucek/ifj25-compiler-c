import "ifj25" for Ifj
class Program {
    static main() {
    var a
    a = 5
    if( a is Num ) {
        a = 2
    } else {
        a = 1
    }
    __d = Ifj.write(a)
    var b
    b = "string"
    if( b is String ) {
        b = "string2"
    } else {
        b = "string3"
    }
    __e = Ifj.write(b)
    }
}