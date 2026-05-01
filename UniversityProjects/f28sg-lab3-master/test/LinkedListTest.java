import static org.junit.Assert.*;

import org.junit.Before;
import org.junit.Test;


public class LinkedListTest {

	LinkedList l;
	
	@Before
	public void setup(){
		l = new LinkedList();
	}
	/*
	 * Part 1: implement these methods
	 */
	@Test
	public void testSizeEmpty() {
		// test l.size() for an empty linked list
		assertEquals(0, l.size());
	}

	@Test
	public void testSizeMany() {
		// test l.size() after adding some numbers to the linked list
		l.addAtHead(10);
		l.addAtHead(20);
		l.addAtHead(30);
		assertEquals(3, l.size());
	}
	
	@Test
	public void testSizeTwice() {
		// test l.size() twice after adding some numbers to the linked list
		l.addAtTail(1);
		l.addAtTail(2);
		l.addAtTail(3);
		int first = l.size();
		int second = l.size();
		assertEquals(3, first);
		assertEquals(3, second);
	}

	@Test
	public void testTotalEmpty() {
		// test l.total() for an empty linked list
		assertEquals(0, l.total());
	}

	@Test
	public void testTotalMany() {
		// test l.total() after adding some numbers to the linked list
		l.addAtTail(5);
		l.addAtTail(10);
		l.addAtTail(15);
		assertEquals(30, l.total());
	}
	
	@Test
	public void testTotalTwice() {
		// test l.total() twice after adding some numbers to the linked list
		l.addAtHead(1);
		l.addAtHead(2);
		l.addAtHead(3);
		int first = l.total();
		int second = l.total();
		assertEquals(6, first);
		assertEquals(6, second);
	}
	
	@Test(expected=LinkedListException.class)
	public void testRemoveAtHeadEmpty() {
		l.removeAtHead();
	}
	
	@Test(expected=LinkedListException.class)
	public void testRemoveAtTailEmpty() {
		l.removeAtTail();
	}
	
	/*
	 * Optional part
	 */
	
//	@Test
//	public void testReverse() {
//		l.addAtHead(5);
//		l.addAtHead(2);
//		l.addAtHead(10);
//		l.reverse();
//		assertEquals(5, l.removeAtHead());
//		assertEquals(2, l.removeAtHead());	
//		assertEquals(10, l.removeAtHead());	
//	}

}
//