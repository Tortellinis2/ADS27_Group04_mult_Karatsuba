Karatsuba Algorithm

HISTORY

DESIGN AND HISTORICAL CONTEXT  
The Karatsuba algorithm was originally developed in 1960 by a Russian scientist Anatoly Karatsuba. At the time he was a 23 year old post-graduate student. Two years later, in 1962, his discovery was published by his scientiﬁc advisor Kolmogorov in a paper, alongside with a different theorem developed by his peer Yuri Ofman. 

What has led Karatsuba to the invention of the ﬁrst fast computational method was the negation of another hypothesis, on the complexity of multiplication being *O*(n^2), which was stated by Kolmogorov in his seminar. Within a week of it Karatsuba managed to discover a faster method, which was later given the name of *Karatsuba multiplication (*also known as *Karatsuba algorithm).* 

CURIOSITIES  
This part of the discovery also has an interesting story behind it. According to Karatsuba's later memoirs, he didn't even know that the paper was published under both his and Ofman's names until he received its reprints in 1962\. Kolmogorov also reportedly ended his seminar right after Karatsuba presented the proof. At the time Soviet computers were still massive machines using vacuum tubes and performing only thousands of operations per second. For this reason reducing the number of multiplications was especially important.

LEGACY

TOOM-COOK (TOOM-3 AND TOOM-K)  
First branching of it was the Toom-Cook or Toom-3 from 1963 (also evolved to Toom-k)  which is a direct mathematical generalization of Karatsuba. It involves the splitting of a number into 3 (or k parts depending whether Toom-3 or Toom-k) which reduces the multiplications implicated. So instead of cutting the number in 2 it cuts it in 3 parts, which brings down the cost to about O(n^1.465). As for Toom-k it generalizes this operation to k parts, with 2k-1 multiplications.

For this reason it is implemented in libraries like: Java’s BigInteger class or GNU Multiple Precision Arithmetic Library (GMP). It is also found in .NET which utilizes it for very large integers which outsize Karatsuba but still too small for the Fast Fourier Transforms (FFT).

STRASSEN’S ALGORITHM (MATRIX MULTIPLICATION)

Although Strassen's algorithm from 1969 is not an integer multiplication algorithm, it is structurally identical to Karatsuba's and is applied to matrices. Also it is not an actual descendant of Karatsuba’s since it was developed for a different reason (multiplications with matrices). It applied the same divide and conquer principle to show that two 2x2 matrices can be multiplied using just 7 multiplications rather than the 8 that would be required by schoolbook methods (at the cost of a few extra additions). Applied recursively to blocks, this reduces the cost of multiplying an n x n matrix from O(n³) to approximately O(n^2.807).

Modified versions are used in HPC (High-Performance Computing), graphics pipelines and training deep learning models where the large matrix multiply is the dominant cost.

KARATSUBA TODAY  
Meanwhile Karatsuba multiplication is still used in Python once its used chunks of big integers get large enough, which is around 630 digits. After that it moves to a more efficient algorithm. Another use can be found in cryptography. RSA and Elliptic Curve Cryptography (ECC) depend on multiplying massive, multi-hundred-digit prime numbers. To speed up their security protocols hardware accelerators like FPGAs and ASICs implement Karatsuba.

RECONSTRUCTION

PSEUDOCODE  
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

AMBIGUITIES  
In the original paper Karatsuba considered the squaring of binary numbers containing 2m digits, which were then split into two halves of m digits. The calculations were also based on powers of two, without considering numbers of different lengths. In our implementation we decided not to limit the numbers to these sizes. Instead we use half \= MAX(na, nb) DIV 2 for splitting both operands. This also means that if one of the numbers is much shorter than the other, its upper part might be empty. For this reason we added two additional cases, where only the longer number is split and two recursive multiplications are performed instead of three.

Another difference is the method used for multiplication. The original paper first obtained multiplication from squaring, using ab \= ¼\[(a+b)² − (a−b)²\], and then reduced the squaring of a 2m-digit number to three smaller squarings. Meanwhile our implementation calculates the three products directly: a\_lo × b\_lo, a\_hi × b\_hi and (a\_lo+a\_hi)(b\_lo+b\_hi). The middle term is then found by subtracting the first two products from the third. The addition of the two halves can also produce an extra digit. While the original paper uses (2a+b)² \= 4a² \+ 4ab \+ b², with b being either 0 or 1, we decided to simply allocate one additional limb for each sum.

The original work does not state at what point the algorithm reverts to normal multiplication. As mentioned previously, we found that Karatsuba becomes advantageous from around 64-limbs. However, the minimum value for which the algorithm will work is 4 – attempting to use 2 resulted in non-terminating recursive calls and hence a stack-overflow. Using 3 resulted in a crash for 3×3 limb inputs. Consequently, any value less than 4 is automatically set to 4\.

Whilst the original work uses binary numbers, we used 64-bit limbs based on 2^64. As noted earlier, two 64-bit numbers can generate a 128-bit product, but there is no portable C++ type to represent such values (when using \-Wpedantic). To overcome this problem we broke each number up into 32-bit sections and then multiplied these. Additionally, we strip out any zero limbs from products – so that multiplying by zero produces an empty product.

As mentioned above, Karatsuba employed N and T to define a multiplying machine where N was less than or equal to ${m}^{{\log }_{2}3}$ and T less than or equal to $({\log }_{2}m{)}^{2}$. Instead, we have analysed the precise number of limb-level operations (including carry and borrow operations) involved in both multiplication, addition and subtraction. Both the number of memory allocations made, and peak memory use were also analysed. Again, these allow us to compare the two approaches but not with the original work’s data.

To analyse run-times we used steady\_clock and took the median of multiple test runs. As the Makefile did not define NDEBUG, debug checks were also included in the analysis – so that run-times may differ between different machines. Both approaches were however tested in exactly the same environment.

Finally, the implementation only considers unsigned integers. Negative numbers, division and conversion to decimal were not included.

EVALUATION: THEORETICAL APPROACH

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

EVALUATION: EXPERIMENTAL APPROACH

IMPLEMENTATION  
For the implementation we will be using two files, karatsuba.cpp containing the Karatsuba algorithm and multiply.cpp containing the traditional multiplication method. To see how the algorithm works let's go through the pseudocode of the functions involved and check the recursion on a small scale example. We will then compare the results with the measurements from bench.csv. The pseudocode follows the code itself, meaning that we can also use it to see how many operations are performed in each part.

The measurements are given in bytes for memory (peak\_aux\_bytes) and microseconds for time (median\_us).

# CONVENTIONS

First we have to consider how the numbers are stored. Instead of using individual digits, the implementation works with unsigned 64-bit limbs. Limbs are unsigned 64-bit words stored in little-endian order with A\[0\] being the least significant limb. They are placed in little-endian order, meaning that the first one (A\[0\]) contains the least significant part of the number. For the calculations we use B \= 2^64, with all word arithmetic performed modulo B. Meanwhile x \+ k refers to an array starting at index k and LEN(x) gives us its length. 

Another thing we have to consider is memory. For this we use ALLOC(n), which creates a buffer of n limbs, all initially equal to zero. One limb takes 8 bytes, so each allocation adds 8n bytes to the memory currently used. The number of allocations is counted by alloc\_count, while peak\_aux\_bytes keeps track of the largest amount used at once. 

The memory is then released when the buffers are no longer needed. FREE(x) does this directly, while the other local buffers are released when the function returns, apart from the one containing the result. In the recursive calls thr, m and the memory tracker are passed along without any changes. The only value which changes is the depth of recursion. 

The pseudocode also contains ASSERT, which is used for checking the correctness of certain operations. These checks are not included in the counters. Meanwhile the operations which are counted have m.limb\_ops increased directly in the pseudocode. 

For the execution time we use heritage::ScopedTimer from ADS\_metrics.hpp. It is started by both KARATSUBA() and multiply() before anything else is done, including checking for empty inputs. When the function finishes, the time is added to m.elapsed\_us. This means that if the same metrics object is used again, the previous time will still be included. Because of this we use a new object for every measurement. 

# SCHOOLBOOK KERNAL

SCHOOLBOOK-RAW computes the full product of two limb sequences into a zero-filled output buffer. It uses MUL-64 which multiplies two 64-bit words and returns the 128-bit result as a low and a high word. MUL-64 in turn splits each operand into 32-bit halves so that each partial product will fit in 64 bits.

1  PROCEDURE MUL-64(a, b)  
2  	MASK ← 0xFFFFFFFF  
3  	a0 ← a AND MASK ; a1 ← a \>\> 32  
4  	b0 ← b AND MASK ; b1 ← b \>\> 32  
5  	p0 ← a0 · b0 ; p1 ← a0 · b1 ; p2 ← a1 · b0 ; p3 ← a1 · b1  
6  	mid ← (p0 \>\> 32\) \+ (p1 AND MASK) \+ (p2 AND MASK)  
7  	lo ← (p0 AND MASK) OR (mid \<\< 32\)  
8  	hi ← p3 \+ (p1 \>\> 32\) \+ (p2 \>\> 32\) \+ (mid \>\> 32\)  
9  	RETURN (lo, hi)  
10 END PROCEDURE  
 

All the partial sums fit into 64 bits, with the largest possible value of mid being 3(2^32 − 1). 

The SCHOOLBOOK-RAW function then uses MUL-64 to multiply each limb of the first number with every limb of the second: 

1  PROCEDURE SCHOOLBOOK-RAW(x, na, y, nb, r, m)  
2  	FOR i ← 0 TO na − 1 DO  
3          carry ← 0  
4      	FOR j ← 0 TO nb − 1 DO  
5              (p.lo, p.hi) ← MUL-64(x\[i\], y\[j\])  
6              s1 ← p.lo \+ r\[i \+ j\]                  // mod B  
7              c1 ← (s1 \< p.lo) ? 1 : 0  
8              s2 ← s1 \+ carry                       // mod B  
9              c2 ← (s2 \< s1) ? 1 : 0  
10             r\[i \+ j\] ← s2  
11             carry ← p.hi \+ c1 \+ c2  
12             m.limb\_ops ← m.limb\_ops \+ 1  
13     	END FOR  
14     	r\[i \+ nb\] ← carry                    	// assignment, not addition  
15 	END FOR  
16 END PROCEDURE  
 

For this function the output buffer has to contain at least na \+ nb limbs, be filled with zeros and be separate from the inputs. 

We can note that on line 14 the carry is assigned rather than added. This is possible because the position i \+ nb has not been used by any of the previous rows. 

The carry also cannot overflow, since even the largest possible product together with the carries is smaller than B²: (B − 1)² \+ 2(B − 1\) \< B².

HELPERS FOR THE RECUSION

For the recursion we also need three additional functions, used for adding and subtracting the different parts of the numbers. 

The first one is ADD-INTO, which adds one sequence of limbs into another. If a carry is produced it continues through the remaining limbs until there is no carry left. 

1  PROCEDURE ADD-INTO(dst, dst\_len, src, src\_len, m)  
2  	ASSERT src\_len \<= dst\_len  
3  	carry ← 0  
4  	i ← 0  
5  	WHILE i \< src\_len DO  
6      	s1 ← dst\[i\] \+ src\[i\]                 	// mod B  
7      	c1 ← (s1 \< dst\[i\]) ? 1 : 0  
8      	s2 ← s1 \+ carry                      	// mod B  
9      	c2 ← (s2 \< s1) ? 1 : 0  
10         dst\[i\] ← s2  
11         carry ← c1 \+ c2  
12         m.limb\_ops ← m.limb\_ops \+ 1  
13     	i ← i \+ 1  
14 	END WHILE  
15 	WHILE carry ≠ 0 AND i \< dst\_len DO            // propagate carry  
16         carry ← (dst\[i\] \= B − 1\) ? 1 : 0  
17         dst\[i\] ← dst\[i\] \+ 1                      // mod B  
18         m.limb\_ops ← m.limb\_ops \+ 1  
19     	i ← i \+ 1  
20 	END WHILE  
21 	ASSERT carry \= 0  
22 END PROCEDURE  
 

The carry can only be 0 or 1\. If c1 \= 1, the result s1 cannot exceed B − 2, meaning that adding the previous carry will not cause another overflow. Meanwhile SUB-FROM performs subtraction in a similar way, but instead of carrying it has to consider borrowing. 

SUB-FROM subtracts one sequence from another in place, with the same structure and borrow propagation.

1  PROCEDURE SUB-FROM(x, x\_len, y, y\_len, m)  
2  	ASSERT y\_len \<= x\_len  
3  	borrow ← 0  
4  	i ← 0  
5  	WHILE i \< y\_len DO  
6      	d ← x\[i\] − y\[i\]                      	// mod B  
7      	b1 ← (x\[i\] \< y\[i\]) ? 1 : 0  
8      	x\[i\] ← d − borrow                    	// mod B  
9          borrow ← b1 OR ((d \< borrow) ? 1 : 0\)	// previous borrow on the right  
10         m.limb\_ops ← m.limb\_ops \+ 1  
11     	i ← i \+ 1  
12 	END WHILE  
13 	WHILE borrow ≠ 0 AND i \< x\_len DO            // propagate borrow  
14         borrow ← (x\[i\] \= 0\) ? 1 : 0  
15     	x\[i\] ← x\[i\] − 1                      	// mod B  
16         m.limb\_ops ← m.limb\_ops \+ 1  
17     	i ← i \+ 1  
18 	END WHILE  
19 	ASSERT borrow \= 0  
20 END PROCEDURE  
 

On line 9, the test d \< borrow is true only when d \= 0 and borrow \= 1, in which case the subtraction borrows as well. The right-hand side must be evaluated with the previous value of borrow, which is why the update is written in that order.

ADD-SHIFTED adds a source at a given offset into an output buffer and truncates it at the end of the buffer. The truncation is safe only because the discarded limbs are zero, and the loop on lines 4–6 checks this in debug builds.

1  PROCEDURE ADD-SHIFTED(out, out\_len, shift, src, src\_len, m)  
2  	IF shift \< out\_len THEN room ← out\_len − shift ELSE room ← 0  
3  	use ← MIN(src\_len, room)  
4  	FOR i ← use TO src\_len − 1 DO  
5          ASSERT src\[i\] \= 0                        // debug: discarded limbs are zero  
6  	END FOR  
7  	IF use \> 0 THEN  
8          ADD-INTO(out \+ shift, room, src, use, m)  
9  	END IF  
10 END PROCEDURE

Only the limbs which fit into the output are added. The remaining ones are ignored, but this is only possible if they are equal to zero. For this reason the function also checks the discarded limbs on lines 4–6. 

# THE RECURSION

KARATSUBA-REC multiplies two sequences of lengths na and nb. Below the threshold it calls the schoolbook kernel. Above it, it splits each operand at a point h close to half of the longer one. The lower parts have length l and the upper parts length h\_up, and the split point is the same for both operands.

1  PROCEDURE KARATSUBA-REC(a, na, b, nb, depth)  
2      m.max\_depth ← MAX(m.max\_depth, depth)  
3  	IF na \<= thr OR nb \<= thr THEN  
4      	out ← ALLOC(na \+ nb)  
5          SCHOOLBOOK-RAW(a, na, b, nb, out, m)  
6          RETURN out  
7  	END IF  
8  	half ← MAX(na, nb) DIV 2  
9  	la ← MIN(half, na)  
10 	ha ← na − la  
11 	lb ← MIN(half, nb)  
12 	hb ← nb − lb  
13 	total ← na \+ nb  
14  
15 	IF ha \= 0 THEN                            	// fast path 1: na \<= half  
16     	z0 ← KARATSUBA-REC(a, la, b, lb, depth \+ 1\)        // a · b\_lo  
17     	z1 ← KARATSUBA-REC(a, la, b \+ lb, hb, depth \+ 1\)   // a · b\_hi  
18     	out ← ALLOC(total)  
19         ADD-SHIFTED(out, total, 0, z0, LEN(z0))  
20         ADD-SHIFTED(out, total, half, z1, LEN(z1))  
21         RETURN out  
22 	END IF  
23  
24 	IF hb \= 0 THEN                            	// fast path 2: nb \<= half  
25     	z0 ← KARATSUBA-REC(a, la, b, lb, depth \+ 1\)        // a\_lo · b  
26     	z1 ← KARATSUBA-REC(a \+ la, ha, b, lb, depth \+ 1\)   // a\_hi · b  
27     	out ← ALLOC(total)  
28         ADD-SHIFTED(out, total, 0, z0, LEN(z0))  
29         ADD-SHIFTED(out, total, half, z1, LEN(z1))  
30         RETURN out  
31 	END IF  
32  
33 	// General case: la \= lb \= half, and ha \> 0, hb \> 0  
34 	z0 ← KARATSUBA-REC(a, half, b, half, depth \+ 1\)          	// a\_lo · b\_lo  
35 	z2 ← KARATSUBA-REC(a \+ half, ha, b \+ half, hb, depth \+ 1\)	// a\_hi · b\_hi  
36 	sa ← ALLOC(MAX(half, ha) \+ 1\)  
37     ADD-INTO(sa, LEN(sa), a, half, m)  
38     ADD-INTO(sa, LEN(sa), a \+ half, ha, m)                   	// sa \= a\_lo \+ a\_hi  
39 	sb ← ALLOC(MAX(half, hb) \+ 1\)  
40     ADD-INTO(sb, LEN(sb), b, half, m)  
41     ADD-INTO(sb, LEN(sb), b \+ half, hb, m)                   	// sb \= b\_lo \+ b\_hi  
42 	z1 ← KARATSUBA-REC(sa, LEN(sa), sb, LEN(sb), depth \+ 1\)  	//  
 43  FREE(sa) ; FREE(sb)  
44  SUB-FROM(z1, LEN(z1), z0, LEN(z0), m)                    // z1 ← z1 − z0  
45  SUB-FROM(z1, LEN(z1), z2, LEN(z2), m)                    // z1 ← z1 − z2  
46  out ← ALLOC(total)  
47  ADD-SHIFTED(out, total, 0, z0, LEN(z0), m)  
48  ADD-SHIFTED(out, total, half, z1, LEN(z1), m)  
49  ADD-SHIFTED(out, total, 2 · half, z2, LEN(z2), m)  
50  RETURN out  
51 END PROCEDURE  
 

# EXAMPLE

To understand how the recursion works let's try multiplying two small sequences of limbs: 

a \= \[1, 2, 3, 4, 5\] b \= \[6, 7, 8, 9, 10\] 

For this example we will be using a threshold of 4 limbs, otherwise the algorithm would immediately switch to traditional multiplication. The numbers are also small enough that no carry or borrow propagation is needed. These cases are tested separately in test\_karatsuba.cpp using limbs filled with ones. The expected result from traditional multiplication is: 

\[6, 19, 40, 70, 110, 114, 106, 85, 50\] 

Since both numbers have 5 limbs, the algorithm splits them at h \= 2, giving us two lower parts of 2 limbs and two upper parts of 3 limbs. Let's start by calculating z0 and z2: 

z0 \= \[1, 2\] × \[6, 7\] \= \[6, 19, 14, 0\] z2 \= \[3, 4, 5\] × \[8, 9, 10\] \= \[24, 59, 106, 85, 50, 0\] 

Both are calculated using traditional multiplication because their operands are already below the threshold. Their output buffers take 32 and 48 bytes, bringing the memory usage to 80 bytes. Next we calculate the sums of the lower and upper parts: 

sa \= \[4, 6, 5, 0\] sb \= \[14, 16, 10, 0\] 

These two buffers increase the memory usage to 112 and then 144 bytes. Multiplying them gives us: 

z1 \= \[56, 148, 206, 140, 50, 0, 0, 0\] 

At this point the memory usage reaches 208 bytes. After releasing sa and sb it goes back down to 144 bytes. Now we subtract z0 and z2 from z1, leaving us with: 

z1 \= \[26, 70, 86, 55, 0, 0, 0, 0\] 

We can check this result by calculating the cross products directly: 

\[8, 25, 28, 20\] \+ \[18, 45, 58, 35\] \= \[26, 70, 86, 55\] 

Finally the three products are combined using ADD-SHIFTED, giving us: 

\[6, 19, 40, 70, 110, 114, 106, 85, 50, 0\] 

The output buffer contains 10 limbs and brings the memory usage to its highest point of 224 bytes. After the temporary buffers are released it goes back down to 80 bytes, with the remaining memory being released by the caller. The last zero limb is then removed, leaving us with the expected result of 9 limbs. 

The counters for this example are shown below: 

| Counter | Karatsuba, 5 × 5 | Schoolbook, 5 × 5 |
| :---- | :---- | :---- |
| limb\_ops | 67 | 25 |
| alloc\_count | 6 | 1 |
| peak\_aux\_bytes | 224 B | 80 B |
| max\_depth | 1 | 0 |

 

The 67 operations split as 29 in the base products, 10 in the two sums, 18 in the shifted additions and 10 in the subtractions. The six allocations are z0, z2, sa, sb, the base product of sa and sb and the output. The general case therefore does more work and uses more memory than the schoolbook kernel at this size.

# BENCHMARK RESULTS

To thoroughly test the hypothesis let’s try multiplying pairs of numbers with growing numbers of digits. To get concrete results we will be using the same benchmark, compiled with gcc 12.2.0 at \-O2 on an AMD x86\_64 machine (3099.885 MHz). Each test was repeated several times and the median was taken as the result. The threshold for Karatsuba was set to 32 limbs. 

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

   
We can note that the traditional method is indeed faster when multiplying smaller numbers, although the difference is almost nonexistent. At 16 and 32 limbs Karatsuba doesn't actually use recursion because of the threshold, meaning both methods perform traditional multiplication. The small differences in time are therefore just measurement variations.

However, once the numbers reach 64 limbs Karatsuba starts performing better. At 2048 limbs it is already around 4.1 times faster than the traditional method. This improvement does come with a larger memory usage, which in our tests increased from 12,256 bytes at 256 limbs to 98,464 bytes at 2048 limbs.

SOURCES

* R. Crandall & C. Pomerance. *Prime Numbers – A Computational Perspective*. Second Edition, Springer, 2005\. Section 9.5.1: Karatsuba and Toom–Cook methods, pg. 473\.  
* GNU Multiple Precision Arithmetic Library. (n.d.). *Multiplication algorithms*. [https\://gmplib.org/manual/Multiplication-Algorithms](https://gmplib.org/manual/Multiplication-Algorithms)  
* Hartnett, K. (2019, April 11). Mathematicians discover the perfect way to multiply. *Quanta Magazine*. [https\://www\.quantamagazine.org/mathematicians-discover-the-perfect-way-to-multiply-20190411/](https://www.quantamagazine.org/mathematicians-discover-the-perfect-way-to-multiply-20190411/)  
* Karatsuba, A., & Ofman, Y. (1962). Multiplication of multidigit numbers on automata \[In Russian\]. *Doklady Akademii Nauk SSSR*, 145(2), 293–294. (English translation in *Soviet Physics–Doklady*, 7, 595–596, 1963).  
* Karatsuba, E. A. (2013). Scientific achievements of Anatolii Alekseevich Karatsuba. *Proceedings of the Steklov Institute of Mathematics*, 280(1), 1–12. [https\://www\.researchgate.net/publication/257366792\_Scientific\_achievements\_of\_Anatolii\_Alekseevich\_Karatsuba](https://www.researchgate.net/publication/257366792_Scientific_achievements_of_Anatolii_Alekseevich_Karatsuba)  
* Python Software Foundation. (n.d.). *CPython: longobject.c (Karatsuba multiplication implementation)*. GitHub. [https\://github.com/python/cpython/blob/main/Objects/longobject.c](https://github.com/python/cpython/blob/main/Objects/longobject.c)  
* *Scientific American*. (2026). Mathematicians still don't know the fastest way to multiply numbers. [https\://www\.scientificamerican.com/article/mathematicians-still-dont-know-the-fastest-way-to-multiply-numbers/](https://www.scientificamerican.com/article/mathematicians-still-dont-know-the-fastest-way-to-multiply-numbers/)