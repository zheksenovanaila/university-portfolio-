// exception used for Q5
class CalculateException extends RuntimeException{    
	public CalculateException(String err) {
		super(err);
	}
}

public class Calculator {

	/*
	 *  Methods for Part 3
	 */ 
	public static int calculate(String [] cmds){
		Stack pstack = new Stack(100); // create a stack with a capacity of 100
		Reverse.reverse(cmds); // invert the order of the input array (if needed for the algorithm)
		
		for(int i = 0; i < cmds.length; i++) { 
			if(isNumber(cmds[i])) {
				// if it's a Number,convert and push onto the stack
				pstack.push(convert(cmds[i]));
			} else {
				// if token is an operator, pop two values and compute
				          int firstOpernd = (int) pstack.pop();
				          int secondOpernd = (int) pstack.pop();
				          String oper = cmds [i];
				          int result = applyOp(firstOpernd, oper, secondOpernd);
				          pstack.push(result); // Push the result back onto the stack
		    }	          
		}
		//the stack should end up with just the final result
		int result = (int) pstack.pop();
		return result;
	}
	// turns a string into an integer; throws a custom exception if it fails
	public static int convert(String s) throws NumberFormatException{
		try {
			return Integer.parseInt(s);
		} catch (NumberFormatException e) {
			throw new CalculateException("Invalid number format:" + s);
		}
	}
	// checks if a string represents a valid integer
	public static boolean isNumber(String s) {
		//check if the string is a valid integer(may start with an optional "-")
		try {
			Integer.parseInt(s);
			 return true;
		} catch(NumberFormatException e) {
			return false;
		}
			
	}

	// apply the operator after converting the numbers
	public static int applyOp(int fst,String op,int snd){
		switch (op) {
		case "+":
			return fst + snd;
		case "-":
			return fst - snd;
		case "*":
			return fst * snd;
		case "/":
			return fst / snd;
			default:
				throw new CalculateException("Unknown operator:" +op);
		}
	}
}
//