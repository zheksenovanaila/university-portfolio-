import java.awt.Frame;
import java.awt.Graphics;
import java.awt.Graphics2D;
import java.awt.Rectangle;
import java.awt.event.WindowAdapter;
import java.awt.event.WindowEvent;
import java.awt.geom.Rectangle2D;

public class RecursiveSquares extends Frame {

	public RecursiveSquares() {
		setSize(300, 300);
		addWindowListener(new WindowAdapter() {
			public void windowClosing(WindowEvent windowEvent) {
				System.exit(0);
			}
		});
	}

	private void drawSquare(Graphics2D g, int xPosition, int yPosition, int length, int n) {
		if (n == 0 || length <= 0) {
			return;
		}
		
		g.draw(new Rectangle2D.Double(xPosition, yPosition, length, length));
		
		int halfLength = length / 2;
		int offset = halfLength / 2;
		
		// Top-left corner: move up and left by offset
		drawSquare(g, xPosition - offset, yPosition - offset, halfLength, n - 1 );
		// top-right corner: move right from the current position and up
		drawSquare(g, xPosition + length - offset, yPosition - offset, halfLength, n - 1);
		// bottom-left corner:shift down and to the left from the current position
		drawSquare(g, xPosition - offset, yPosition + length - offset, halfLength, n - 1);
		// bottom-right corner:shift down and to the right from the current position
		drawSquare(g, xPosition + length - offset, yPosition + length - offset, halfLength, n - 1);
	}
	
	@Override
	public void paint(Graphics g) {
		Graphics2D g2 = (Graphics2D) g;
		// recursive pattern of order n
		int n = 4;
		drawSquare(g2, 100, 100, 100, n);
	}

	public static void main(String[] args) {
		RecursiveSquares squaresGUI = new RecursiveSquares();
		squaresGUI.setVisible(true);
	}
}//
