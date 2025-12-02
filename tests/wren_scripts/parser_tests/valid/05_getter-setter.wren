import "ifj25" for Ifj
class Program {
    static main() {
        test_val = 10
        var a
        a = test_val
        __d = Ifj.write(a)
    }

    static test_val=(val) {
        __g = val
    }

    static test_val {
        return __g
    }
}