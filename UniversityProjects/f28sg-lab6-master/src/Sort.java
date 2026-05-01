
public class Sort {

	/*
	 * Part 4: complete method
	 */
	/**
	 * Sorts an array using a priority queue.
	 * 
	 * The effect of calling this method is that the input 'arr' array is
	 * updated in-place, rather than creating a new array holding the sorted value.
	 * 
	 * TODO Where N is the number of elements in the array the complexity is:
	 *
	 * O(N log N)
	 * 
	 * Because: TODO Inserting and removing N elements from a priority queue each take O(N log N).
	 * 
	 * @param arr the array to be sorted in-place
	 */
	public static void sort(int[] arr) {
		if(arr == null || arr.length == 0)
			return;
		PriorityQueue pq = new PriorityQueue(arr.length);
		
		for(int num : arr) {
			pq.insert(num);
		}
		 for (int i = 0; i < arr.length; i++ ) {
			 arr[i] = pq.removeMin();
			 }

	}
	
	public static void main(String[] args){
		int[] arr = {53,3,5,2,4,67};
		Sort.sort(arr);
		// should be printed in order
		for (int i = 0; i < arr.length; i++) {
			System.out.println(arr[i]);
		}
	}
	
}
///