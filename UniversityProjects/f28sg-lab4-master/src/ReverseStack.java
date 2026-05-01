public class ReverseStack {


	/*
	 * 1: complete implementation
	 */
	/** Reverses the order of elements in the given stack
	 * 
	 * TODO Where N is the number of elements in the stack the complexity is:
	 *
	 * O(N)
	 * 
	 * Because: TODO
	 * 
	 * @param st the stack to be reversed
	 */
	public static <T> void reverseStack(Stack<T> st){
		Queue<T> q = new Queue<T>(st.size()+1);
		// TODO complete this implementation
		while (!st.isEmpty()) {
			q.enqueue(st.pop());
		}
		while (!q.isEmpty()) {
			st.push(q.dequeue());
		}
	}
//
	
	
	
}
