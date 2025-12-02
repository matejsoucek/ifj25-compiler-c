import "ifj25" for Ifj
class Program {
    static main() {
        test_val = "Hello, World!"
        var a
        a = test_val

        if (a == "Hello, World!") {
            __d = Ifj.write("0")
        }
        else {
            __d = Ifj.write("1")
        }

        if(a is String) {
            __d = Ifj.write("0")
        } else {
            __d = Ifj.write("1")
        }
    }

    static test_val=(val) {
        __g = val
    }

    static test_val {
        return __g
    }
}