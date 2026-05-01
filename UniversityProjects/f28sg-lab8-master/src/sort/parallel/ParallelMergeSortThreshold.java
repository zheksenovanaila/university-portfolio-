package sort.parallel;

import java.util.Iterator;
import java.util.LinkedList;
import java.util.concurrent.ForkJoinPool;
import java.util.concurrent.RecursiveTask;

import sort.sequential.SequentialMergeSort;
import sort.sequential.SortingCommon;
import utils.Benchmark;

/*
 * Merge Sort results with thresholding
 * ~~~~~~~~~~~~~~~~~~
 *
 * After parallelisation:
 * - 1 thread
 *   - no threshold:     5581ms
 *   - threshold=128:    5334ms
 *   - threshold=512:    4515ms
 *   - threshold=2048:   5749ms
 *   - threshold=8192:   5746ms
 *
 * - 2 threads
 *   - no threshold:     3709ms
 *   - threshold=128:    4417ms
 *   - threshold=512:    4420ms
 *   - threshold=2048:   3853ms
 *   - threshold=8192:   3999ms
 *   
 *   - 4 threads
 *   - no threshold:     3935 ms
 *   - threshold=128:    4420 ms
 *   - threshold=512:    4317 ms
 *   - threshold=2048:   3424 ms   
 *   - threshold=8192:   4121 ms
 *   
 *  - 8 threads
 *   - no threshold:     3643 ms
 *   - threshold=128:    3995 ms
 *   - threshold=512:    4074 ms
 *   - threshold=2048:   3247 ms   
 *   - threshold=8192:   3686 ms
 *
 *   <insert more if you have more than 2 CPU cores>
 *
 * Parameters of the shortest runtime:
 * - runtime: 3247ms
 * - how many threads: 8
 * - threshold value:  2048
 * 
 * Best parallel speedup:
 * Speedup S = T₁ / Tₚ
 * - speedup = 5581 ms / 3247 ms ≈ 1.72×
 * 
 * Parallelism efficiency:
 * Efficiency E = S / p
 * - 1.72 / 8 ≈ 0.215 → 21.5%
 * 
*/

public class ParallelMergeSortThreshold extends RecursiveTask<LinkedList<Integer>> {
	LinkedList<Integer> arr;
	int threshold;

	public ParallelMergeSortThreshold(LinkedList<Integer> arr, int threshold) {
		this.arr = arr;
		this.threshold = threshold;
	}

	@Override
	protected LinkedList<Integer> compute() {
		int length = arr.size();
		
		        // Q2: rewrite the base case condition and body of this if statement,
				// so that you run:
				//
				// sequential merge sort for small inputs (the "base case")
				// by using SequentialMergeSort.mergeSort(..) 
				//
				// or run
				//
				// parallel merge sort in parallel for large inputs (the "recursive" case)
				
				// Base case: O(N log N)
				// Because small lists are sorted using sequential merge sort.
		
		if (length <= threshold) {
			return SequentialMergeSort.mergeSort(arr);
		}
		// Parallel recursive case: O(N log N)
	     // Same merge-sort structure, but split across threads.
		else {  // parallel case

			/* compute the size of the two sub arrays */
			int halfSize = length / 2;

			/* declare these as `left` and `right` arrays */
			LinkedList<Integer> left = new LinkedList<>();
			LinkedList<Integer> right = new LinkedList<>();

			/* populate the left array with values */
			Iterator<Integer> it = arr.iterator();
			int index = 0;
			while (index < halfSize) {
				left.add(it.next());
				index++;
			}
			
			index = 0;
			while (index < length - halfSize) {
				right.add(it.next());
				index++;
			}
			            // replace this to use the parallel fork/join approach but this
						// time using this ParallelMergeSoftThreshold class to create the two tasks,
						// rather than the ParallelMergeSort class that you used in Q1B. Remember
						// that this time you also need to pass the threshold as the 2nd argument
						// to the constructor.
						// Q2:
			ParallelMergeSortThreshold leftTask = new ParallelMergeSortThreshold(left, threshold);
			ParallelMergeSortThreshold rightTask = new ParallelMergeSortThreshold(right, threshold);
			
			leftTask.fork();// run left side in parallel
			LinkedList<Integer> resultRight = rightTask.compute();
			LinkedList<Integer> resultLeft = leftTask.join();

			/* merge the sorted sub arrays */
			return SequentialMergeSort.merge(resultLeft, resultRight);
			}
	}
            
	/**
	 * Threshold based parallel merge sort
	 * 
	 * @param numbers     the input list
	 * @param threshold   when to switch from parallel divide-and-conquer to
	 *                    sequential divide-and-conquer
	 * @param parallelism how many threads to use in the ForkJoin workpool
	 * @return the sorted list
	 */
	public static LinkedList<Integer> parallelMergeSortThreshold(LinkedList<Integer> numbers, int threshold,
			int parallelism) {
		ForkJoinPool pool = new ForkJoinPool(parallelism);
		ParallelMergeSortThreshold mergeSortTask = new ParallelMergeSortThreshold(numbers, threshold);
		return pool.invoke(mergeSortTask);
		
	}

	/**
	 * Benchmarks threshold based parallel merge sort
	 */
	public static void main(String[] args) {
		/* generates a random list */
		LinkedList<Integer> numbers = SortingCommon.randomList(50000);

		/* gets the number of cores in this computer's CPU */
		int cpuCores = Runtime.getRuntime().availableProcessors();

		/*
		 * 1. prints the runtime for the parallel merge sort from Q1B.
		 * 
		 * 2. prints the runtime for the threshold based parallel merge sort for the
		 * implementation in Q2.
		 */
		for (int threads = 1; threads <= cpuCores; threads *= 2) {
			System.out.print("mergeSort\t no threshold\t\t");
			Benchmark.parallel(new ParallelMergeSort(numbers), threads);
			for (int threshold = 128; threshold <= 8192; threshold *= 4) {
				System.out.print("mergeSort\t threshold=" + threshold + "\t\t");
				Benchmark.parallel(new ParallelMergeSortThreshold(numbers, threshold), threads);
			}
		}
	}

}