Karatsuba Algorithm

HISTORY

DESIGN AND CONTEXT  
The Karatsuba algorithm was originally developed in 1960 by a Russian scientist Anatoly Karatsuba. At the time he was a 23 year old post-graduate student. Two years later, in 1962, his discovery was published by his scientiﬁc advisor Kolmogorov in a paper, alongside with a different theorem developed by his peer Yuri Ofman. 

What has led Karatsuba to the invention of the ﬁrst fast computational method was the negation of another hypothesis, on the complexity of multiplication being *O*(n^2), which was stated by Kolmogorov in his seminar. Within a week of it Karatsuba managed to discover a faster method, which was later given the name of *Karatsuba multiplication (*also known as *Karatsuba algorithm).* 

EVOLUTION OF THE ALGORITHM  
First branching of it was the Toom-Cook or Toom-3 from 1963 (also evolved to Toom-k)  which is a direct mathematical generalization of Karatsuba. It involves the splitting of a number into 3 (or k parts depending whether Toom-3 or Toom-k) which reduces the multiplications implicated.

Thanks to its high practicability it is implemented in libraries like: Java’s BigInteger class or GNU Multiple Precision Arithmetic Library (GMP). It is also found in .NET which utilizes it for very large integers which outsize Karatsuba but still too small for the Fast Fourier Transforms (FFT).

LEGACY

MODERN DECENDANTS  
The original algorithm is still highly practical in this day and age. In particular Toom-Cook is implemented in libraries like Java’s BigInteger class, the GNU Multiple Precision Arithmetic Library (GMP) and .NET. It is usually used for “very large” integers that are too large for the Karatsuba algorithm but still too small to use the Fast Fourier Transforms (FFT). 

Meanwhile Karatsuba multiplication is still used in Python once its used chunks of big integers get large enough, which is around 630 digits. After that it moves to a more efficient algorithm. Another use can be found in cryptography. RSA and Elliptic Curve Cryptography (ECC) depend on multiplying massive, multi-hundred-digit prime numbers. To speed up their security protocols hardware accelerators like FPGAs and ASICs implement Karatsuba.  
RECONSTRUCTION

The pseudocode is provided below:  
**const** BASE \= 10

*/\* Count the size of num in BASE. For example, 12345 has a size of 5 in base 10 and a size of 2 in base 1024\. \*/*  
**function** size\_in\_base(num)  
    string\_num \= num.toString()  
	**return** string\_num.length()

*/\* Split a digit into its low "d" digits and its high digits. For example, split\_at(12345, 3\) will extract the 3 final digits, giving: high=12, low=345. \*/*  
**function** split\_at(num, d)  
	hi \=  num / (BASE ^ d)   
    low \= num % (BASE ^ d) */\* remainder of division \*/*  
	**return** hi, low

**function** karatsuba(num1, num2)  
    **if** (num1 \< BASE or num2 \< BASE)  
        **return** num1 × num2 */\* fall back to traditional multiplication \*/*  
      
    */\* Calculates the size of the numbers. \*/*  
    m \= max(size\_in\_base(num1), size\_in\_base(num2))  
    m2 \= floor(m / 2)   
    */\* m2 \= ceil (m / 2\) will also work \*/*  
      
    */\* Split the digit sequences in the middle. \*/*  
    high1, low1 \= split\_at(num1, m2)  
    high2, low2 \= split\_at(num2, m2)  
      
    */\* 3 recursive calls made to numbers approximately half the size. \*/*  
    z0 \= karatsuba(low1, low2)  
    z3 \= karatsuba(low1 \+ high1, low2 \+ high2)  
    z2 \= karatsuba(high1, high2)  
      
    **return** (z2 × BASE ^ (m2 × 2)) \+ ((z3 \- z2 \- z0) × BASE ^ m2) \+ z0

….

EVALUATION

THEORETICAL APPROACH  
Karatsuba algorithm, in theory, is expected to be able to help to reduce complexity of multiplication from *O*(*${n}^{2}$*) to *$O({n}^{{\log }_{2}3})$.* This improvement happens because Karatsuba multiplication uses three multiplications instead of the usual four. To understand this better let’s assume X and Y are numbers containing n digits. Let’s start by splitting them approximately in half:

$X={X}_{1}{B}^{m}+{X}_{0}$           $Y={Y}_{1}{B}^{m}+{Y}_{0}$, with B base and m \= (n/2)

In traditional multiplication, we would need to calculate four products of  ${X}_{0}$, ${X}_{1}$, ${Y}_{0}$,${\ Y}_{1}$. Meanwhile Karatsuba figured out a method to reach the same result in three:

${z}_{0}={X}_{0}{Y}_{0}$        ${z}_{1}={X}_{1}{Y}_{1}$       ${z}_{2}=({X}_{1}+{X}_{0})({Y}_{1}+{Y}_{0})-{z}_{1}-{z}_{0}$ \= ${X}_{1}{Y}_{0}+{X}_{0}{Y}_{1}$

The three results are then combined to get the final product of X and Y: 

$X*Y={z}_{1}{B}^{2m}+{z}_{2}{B}^{m}+{z}_{0}$  
This method allows us to exchange the last two multiplications with addition and subtraction, helping the algorithm gain efficiency. 

COMPLEXITY ANALYSIS  
The time complexity of the Karatsuba algorithm can be found using the following recurrence relation:

$T(n)=3T(n/2)+\Theta (n)$

*3T(n/2)* here stands for the three recursive multiplications of numbers which are half the original size and *Θ(n)* represents the addition and subtraction operations present. Using the Master Theorem we get that a \= 3, b \= 2\. Then the complexity of Karatsuba is:  
$T(n)=\Theta ({n}^{{\log }_{2}3})\approx \Theta ({n}^{1,585})$

We can immediately see that the Karatsuba algorithm should be faster that traditional multiplication, which would have the complexity of *O*(*${n}^{2}$*). 

EXPERIMENTAL EVALUATION  
To thoroughly test the hypothesis let’s try multiplying pairs of numbers with growing numbers of digits. To get concrete results we will be using the same language, compiler flags and interface.

| Digits (n x n) | Traditional (ms) | Karatsuba (ms) | Delta (ms) |
| :---- | :---- | :---- | :---- |
| 16 x 16 | 0.00105  | 0.00107  | \-0.00002  |
| 32 x 32 | 0.00433  | 0.00437  | \-0.00004  |
| 64 x 64 | 0.01592  | 0.01279  | \+0.00313  |
| 128 x 128 | 0.05924  | 0.04063  | \+0.01861  |
| 256 x 256 | 0.25382  | 0.12804  | \+0.12578  |
| 512 x 512 | 1.00129  | 0.40376  | \+0.59753  |
| 1024 x 1024 | 4.20637  | 1.26738  | \+2.93899  |
| 2048 x 2048 | 15.51166  | 3.76401  | \+11.74765  |

 

We can note that, contrary to our theory, the traditional method is indeed fasted when we are multiplicating  small numbers, but its benefits become clear once the numbers become larger.

SOURCES

* R. Crandall & C. Pomerance. *Prime Numbers – A Computational Perspective*. Second Edition, Springer, 2005\. Section 9.5.1: Karatsuba and Toom–Cook methods, pg. 473\.  
* GNU Multiple Precision Arithmetic Library. (n.d.). *Multiplication algorithms*. [https\://gmplib.org/manual/Multiplication-Algorithms](https://gmplib.org/manual/Multiplication-Algorithms)  
* Hartnett, K. (2019, April 11). Mathematicians discover the perfect way to multiply. *Quanta Magazine*. [https\://www\.quantamagazine.org/mathematicians-discover-the-perfect-way-to-multiply-20190411/](https://www.quantamagazine.org/mathematicians-discover-the-perfect-way-to-multiply-20190411/)  
* Karatsuba, A., & Ofman, Y. (1962). Multiplication of multidigit numbers on automata \[In Russian\]. *Doklady Akademii Nauk SSSR*, 145(2), 293–294. (English translation in *Soviet Physics–Doklady*, 7, 595–596, 1963).  
* Karatsuba, E. A. (2013). Scientific achievements of Anatolii Alekseevich Karatsuba. *Proceedings of the Steklov Institute of Mathematics*, 280(1), 1–12. [https\://www\.researchgate.net/publication/257366792\_Scientific\_achievements\_of\_Anatolii\_Alekseevich\_Karatsuba](https://www.researchgate.net/publication/257366792_Scientific_achievements_of_Anatolii_Alekseevich_Karatsuba)  
* Python Software Foundation. (n.d.). *CPython: longobject.c (Karatsuba multiplication implementation)*. GitHub. [https\://github.com/python/cpython/blob/main/Objects/longobject.c](https://github.com/python/cpython/blob/main/Objects/longobject.c)  
* *Scientific American*. (2026). Mathematicians still don't know the fastest way to multiply numbers. [https\://www\.scientificamerican.com/article/mathematicians-still-dont-know-the-fastest-way-to-multiply-numbers/](https://www.scientificamerican.com/article/mathematicians-still-dont-know-the-fastest-way-to-multiply-numbers/)