09-03-2026. Started a attempt to start documenting my trail and failuers. Working on fixing OrderBook as I am not able to update n_ask or n_bids. Also finsihing up OrderBook::top(int lvl) right now.

09-03-2026. Increamented the aggregate but never actually store within OrderBook::orders_.

09-04-2026. Working on making Cancel, Delete and Excute work with a unseen order_id. Ran into this problem at order_id 16063194...

09-04-2026. Finsihed doctest for test_order_book_remove. Had issues within the excute part, I was accidently doing 

asks_[v.price_ticks] -= v.size

which removed the whole size and therefore erased the whole map[i]


09-04-2026. When erasing order_, rather than looking up order_id I was looking up price_ticks, which it wasn't meant for.

09-04-2026. Working on making the OrderBook code easier to read. Also working on having asserts. However getting a lot of errors with asserts and still can't pass 648 with order_id 16216077

09-04-2026. I have found another bug while working on the previous one. Basically the message won't have anything that's too past it's constructed price range. So now i have to create cases for this too.

09-05-2026. I am still working on fixing the same bug, this is my 8th hour on the same bug. 

09-05-2026. I am just finding out that because LOBSTER ignores those prices, there isn't really anything I can do about it. The only thing that I can try at this point of time is to do a ITCH parser on 50 levels and use that for my seed value (which hopefully works).

09-05-2026. There is no ITCH 50 level that's available for 2012-06-21. Changing it so that I won't match completely with reference orderbook.

09-05-2026. Leaving this as is, as my engine works completely fine, it's just LOBSTER doesn't have data past it's price range. Next plan is to work making a ITCH binary into a complete (if possible lvl 50) message orderbook. 

09-10-2026. Took a 2 day break, was applying to internships. The plan for this week: first try to understand the ITCH format, if I can make a praser within a week, I will do that, other wise I will get a open source praser and make the message. 

12-13-2026. Took a very long break, just finished my sem and getting back on this. From what I have memory of, I am planning on finshing the 50 level message sheet and test it on the engine that is already built. finally got the ITCH data, supposly only some are free. Next is understanding what the ITCH files actaully represent

12-14-2026. Still working on understanding the ITCH binary representation and how its going to work. Thinking of a plan to just read the data rather than storing it in a array due to the large amount of raw data.
Planning on breaking this down into 4 main mini projects.
MP0: getting all the data and understanding the data
MP1: get the framing right, what to skip, what to keep etc...
MP2: Start locating the ticker tag and maybe be able to store in a map??
MP3: be able to decode the whole file with the different symbols
MP4: The full construction and a diff harness

12-16-2026. I am still figuring some things out that will help me fasten the read from the .gz file

12-17-2026. Just learned how to properly load byte stream into memory 1MB at a time. First loading and reading the 'R' of the byte stream.

12-18-2026. Moving on to working on the ItchReader, and hopeful get to scans. I am starting ItchReader through creating the test cases first and then moving onto actually implementing all the things that I need. I then plan to update ItchLocates with ScanStats member variables. 

12-20-2026. Finished working on the first testing, now I am struggling with ItchReader. 

12-21-2026. I finially understand how to make ItchReader. Working on this and hopefully finish MP1 by today.

12-22-2026. I think I have finshied MP1, it looks good, but might have to come back when I am doing debugging for MP3..

12-22-2026. 8:20pm. Just finsihed MP1, starting MP2. I have a clear understand of what MP2 will look like so starting straight away. 

12-24-2026. I finished working on MP2, it was really easy. Now I am working on decoding for MP3. There are somethings that I have to change within the old code so its taking longer than aspected. I have to amount of different symbols with the ITCH that never appear within LOBSTER. So I am looking for ways such that I am keep my conversion as similar as LOBSTER but not sure.
            After this project is done, and before moving on to quequing and more of the advanced things. I am planning on taking a break to learn and make another project (have not decided on the project yet)

12-27-2026. Just finsihed building MP3. Moving towards understanding and starting MP4.

12-28-2026. Working on building MP4. I researched a solid refernce that I could test my final book against and will be using martinobdl. this is the link:https://github.com/martinobdl/ITCH 

I changed the output types around so that they would match mine, other than that everything else is kept the same.


12-29-2026. LEETTSSS GOOO, just got a 100% match with the reference. Everything looks good. Only thing that isn't worked on is the python file (compare_book.py) and ref. 

I am planning on taking a break and working on another project, I will be back to work and expand on the queue as soon as I am done with my other project. 


12-31-2026. There is a lot more I have to do with this project. 
I am planning on changing a lot things while adding other things. I want to start with the following things:



1. Fix the foundation. 
2. Measure Google Benchmark and a latency tool reporting p50/p99/p99.9, will keep map as the baseline. 
3. Rewrite the book, preallocated order pool with 32-bit indices, linked-list queue, flat price levels, custom open addressing hash table for order IDs, one book per symbol, a test proving zero heap allocations while processing events
4. the mmap parser benchmark it against map/the current build
5. Match the current and new made through queue
6. Add a small matching engine. Price-time priority, partial fills, IOC and cancel/replace, checked against a simple reference version with randomized orders.
7. Xcode's CPU Counters maybe get a linux pref running somewhere?
8. Readme updates

1-1-2027. I have noted that when I am coming back to previous code, it takes a mintue to understand what I wrote. So I am planning on making a habit to write comments too. Though I will only write the comments on the new code that I write.