import static org.junit.Assert.*;

import org.junit.Before;
import org.junit.Test;

public class ASearchTest {

	ASearch as;
	/*
	 * Part 1: complete unit tests
	 */
	@Before
	public void setup(){
		as = new ASearch();
		as.addEntry(new Entry("Andrew",111));
		as.addEntry(new Entry("Ben", 543));
		as.addEntry(new Entry("Bob", 278));
		as.addEntry(new Entry("Brian", 419));;
		as.addEntry(new Entry("Ewen",321));
		as.addEntry(new Entry("Peter",123));
		as.addEntry(new Entry("Roger",222));
		
	}
	
	@Test
	public void testLinearSearchOK() {
		// test the linear search method for someone who's in the collection
		int result = as.binarySearch("Peter");
		assertEquals(123, result);
	}

	@Test
	public void testLinearSearchFail() {
		// test the linear search method for someone who's not in the collection
		int result = as.linearSearch("Tom");
		assertEquals(-1, result);
	}
	
	@Test
	public void testBinarySearchOK() {
		// test the binary search method for someone who's in the collection
		int result = as.binarySearch("Roger");
		assertEquals(222, result);
	}
	
	@Test
	public void testBinarySearchFail() {
		// test the binary search method for someone who's not in the collection
		int result = as.binarySearch("Zoe");
		assertEquals(-1, result);
	}
	
	@Test
	public void testBinarySearchBen() {
		assertEquals(543,as.binarySearch("Ben"));
	}
	
	@Test
	public void testBinarySearchBob() {
		assertEquals(278,as.binarySearch("Bob"));
	}
	
	@Test
	public void testBinarySearchBrian() {
		assertEquals(419,as.binarySearch("Brian"));
	}

}
///
