public class TextBlocks {
    static String f(int x) {
        String a = """
            hello   "World"   +  x
              if(x){return "x" ;}
            \""" inside   a  block \\
            """;
        String b = "" + "x";
        String c = """
            {"k":1,  "v":[1,2 ,3]}""";
        return a+b+c+"""
            tail   %d
            """.formatted(x);
    }
}
