public class Recursion {

	// Part 1: complete
	public static int sum(int n){
		if (n<=0) {  //when n less than or equal to zero,the sum is zero
		    return 0;
		}
		return n + sum(n - 1);
		    
	}

	// Part 1 complete
	public static int multiply(int m, int n){
		if (n == 0) {
			return 0; // multiplication by zero gives zero
		}
		if (n > 0) {
			return m + multiply(m, n-1);
		} else {
			return - multiply(m, -n); // handle negative n by inverting its sign
		}
	}
	
	// Part 1: complete
	public static int Fibonacci(int n){
		if (n == 0) {  // base case: F(0) = 0
			return 0;
		}
		if (n == 1) {  // base case: F(1) = 1
			return 1;
		}
		return Fibonacci(n - 1) + Fibonacci(n - 2); // F(n) = F(n-1) + F(n-2)
	}


}//