import "ifj25" for Ifj
class Program {
    static main() {
        __gv = 0
        test_val = 10
        test_val = 20
        test_val = 30
        _d = Ifj.write(__gv)
    }

    static test_val=(val) {
        __gv = __gv + val
        __g = val
        __d = Ifj.write(a)  // undefined variable
    }
}