LOST & FOUND MANAGEMENT SYSTEM
Alyan Arshad & Ebadullah Shaikh

The C++ program is the back end (database, matching, rules).
The "public" folder is the front end (HTML, CSS, JavaScript) shown in the browser.

1. COMPILE
   Windows (MinGW-w64, e.g. MSYS2 or the compiler that comes with Code::Blocks 20.03+):
       g++ -std=c++11 main.cpp -o lost_and_found.exe -lws2_32
   Linux / Mac:
       g++ -std=c++11 main.cpp -o lost_and_found -pthread

   Note: old Dev-C++ 5.x compilers are too old for httplib.h.
   Use MSYS2 (https://www.msys2.org) or Visual Studio if compiling fails.

2. RUN
   Run the program FROM THIS FOLDER (it needs the "public" folder next to it).
   Windows: double-click run.bat, or run lost_and_found.exe in a terminal.

3. OPEN
   Go to http://localhost:8080 in any browser.

Demo accounts (created on first run):
   admin / admin123      ali / 1234      sara / 1234

Data is saved in users.txt, items.txt and claims.txt.
Delete these three files to reset to the demo data.

Files
   main.cpp     server: routes the front end's requests to the database
   database.h   Database class: files, matching algorithm, claims
   users.h      User -> Student / Admin (inheritance + polymorphism)
   models.h     Account, Item, Claim, Match structs + category/location lists
   utils.h      helpers: validation, splitting, date, hashing, keywords
   httplib.h    open-source single-file web server library (MIT licence)
   public/      index.html, style.css, app.js  (the front end)
