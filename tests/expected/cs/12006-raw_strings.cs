class C
{
    string a = """a "b"  c""";
    string b = $"""x="{x+1}" \""";
    string c = """
		{ "a":1,  "b" : [ 2,3 ] }
		if(x){return "";}
		""";
    string d = $$"""
		{"x":{{x+1}}}
		""";
    string e = """"
		three """  quotes
		"""";
    string f = "" + "x"+@"""y""";
    int g=1;
}
