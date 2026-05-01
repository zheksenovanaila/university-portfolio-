/*
 * Queue implementation with a linked list.
 */
public class LQueue {
	
	private class Node {
		Object element;
		Node next;
		
		public Node(Object e, Node n) {
			element = e;
			next = n;
		}
		
		public Node(Object e) {
			element = e;
			next = null;
		}
	}
	
	private Node head;
	private Node tail;
	private int size;
	
	public LQueue(){
		head = null;
		tail = null;	
		size = 0;
	}
	
	/*
	 * Part 3: complete the following methods
	 */
	
	// Part 3: complete	
	/**
	 * Returns true if the queue is empty, false otherwise.
	 * 
	 * TODO Where N is the number of elements in the queue the complexity is:
	 *
	 * O(1)
	 * 
	 * Because: simply checks if head is null (or size is zero), no loops used
	 */
	public boolean isEmpty(){
		return head == null; // dummy value
	}
	
	// Part 3: complete
	/**
	 * Returns how many elements are in the queue.
	 * 
	 * TODO Where N is the number of elements in the queue the complexity is:
	 *
	 * O(1)
	 * 
	 * Because: size is tracked by a dedicated  counter variable
	 */
	public int size(){
		return size; // dummy value 
	}
	
	// Part 3: complete
	/**
	 * Adds a new element to the end of the queue.
	 * 
	 * TODO Where N is the number of elements in the queue the complexity is:
	 *
	 * O(1)
	 * 
	 * Because: new node is linked directly to tail,no traversal needed
	 */
	public void enqueue(Object o) {
		Node newNode = new Node(o);
		 
		if(isEmpty()) {
			head = newNode;
			tail = newNode;
			
		} else {
			tail.next = newNode;
			tail = newNode;
		}
		size++;

	}
	
	// Part 3: complete	
	/**
	 * Removes the element at the front of the queue.
	 * 
	 * TODO Where N is the number of elements in the queue the complexity is:
	 *
	 * O(?)
	 * 
	 * Because: we directly remove the head node
	 */
	public Object dequeue() throws QueueException {
		if (isEmpty()) {
			throw new QueueException("Queue is empty");
		}
		Object frontValue = head.element;
		head = head.next;
		size--;
		
		if (head == null) {
			tail = null;
		}
		return frontValue;
		
	}
	
	// Part 3: complete
	/**
	 * Returns the element at the front of the queue without removing it.
	 * 
	 * TODO Where N is the number of elements in the queue the complexity is:
	 *
	 * O(1)
	 * 
	 * Because: we just access head element directly
	 */
	public Object front() throws QueueException {
		if (isEmpty()) {
			throw new QueueException("Queue is empty");
		}
		return head.element;
		
	}
	
} 
//
