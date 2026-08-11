# Digit-Recognizer
Purely C based 3 layered MLP with 786 input nodes, 400 hidden nodes and 10 output nodes. Trained on MNIST dataset for 30 epochs and achieved test accuracy of 98.5%. Used ReLu function between input and hidden layers and sigmoid function between hidden layer and output layer. Created the UI/UX using Python KivyMD==2.0.0.
Since the MNIST dataset file uses a specialized IDX binary format (idx3-ubyte for images and idx1-ubyte for labels) containing structured byte headers followed by raw pixel or label data, I have built a idx_loader that can load the idx file of any type. 
This has help me to learn how math actually predict the digit and how the Backpropagation algorithm actually works.
