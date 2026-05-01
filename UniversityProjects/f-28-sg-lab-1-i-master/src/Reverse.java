
public class Reverse {

	// Part 2
	//
	// TODO Where N is the length of array 'arr' the complexity is:
	//
	// O(N)
	//
	// Because: TODO we push and pop N elements once each;
	public static void reverse(String[] arr){ 
		if(arr == null || arr.length == 0)return; // no action needed for empty array
		Stack s = new Stack(arr.length);
		
		for (int i = 0; i < arr.length; i++) {
			s.push(arr[i]);
		}
		
		for (int i = 0; i < arr.length; i++) {
			arr[i] = (String)s.pop();
		}

	}
	
}
//