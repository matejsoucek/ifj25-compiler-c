import "ifj25" for Ifj
class Program {
    static main() {
        var str
        str = "ha" * 3
        var test
        test = str
        {
            var st
            st = "OK" * 3
            test = st
        }
        var c
        __d = Ifj.write(test) // Output: hahaha
    }
}