# LellaTouch (Qt, C++ and Arduino)

Desktop app to manage a shop called "Lella Touch": clients, products, purchases, promotions and support. Team project in my 2nd year of the integrated preparatory cycle at ESPRIM, spring 2025.

**My part was the Promotion module and the Arduino display.** This repo contains that part.

## Promotion module

- Add, edit and delete a promotion (product, description, discount in %, start and end date), saved in an Oracle database
- A table with live search and sorting
- Product suggestions while typing in the search field
- The end date can't be set before today
- Export of the promotions table to PDF
- A bar chart of the number of promotions per product (Qt Charts)

### How some parts work

- **Product suggestions:** each time the user types in the search field, the app asks the database for the products whose name or ID contains that text, and fills the product list with them. The query uses a parameter (`bindValue`) instead of gluing the text into the SQL, which protects against SQL injection.
- **Date check:** the minimum of the end date field is set to today, so a promotion that already ended can't be created by mistake.
- **IDs:** `ID_PROMO` is generated in Oracle by a sequence and a trigger, so the app never has to choose an ID itself.

## Arduino display

The app talks to an Arduino Uno over the serial port (57600 baud, COM5 by default, or another port chosen in the app). The Arduino shows the products on a 16x2 LCD screen.

How the exchange works:

1. When the app starts, it reads the products from Oracle and sends them in one message: `DATA:name,category,recommendation;...`
2. The Arduino splits the message and shows the first product
3. The **Next** button in the app sends `NEXT`, and the Arduino moves to the next product
4. The Arduino sends back what it is showing ("Affiche : ..."), and the app displays it, so I can see that the message was received

Each message starts with a keyword (`DATA:`, `NEXT`), so it's easy to read when debugging with the serial monitor.

Sketch: [`arduino/lellatouch_lcd/lellatouch_lcd.ino`](arduino/lellatouch_lcd/lellatouch_lcd.ino) (it needs the `LiquidCrystal_I2C` library).

## Run it

1. Create an ODBC data source for the Oracle database and put its name, user and password in `connection.cpp`
2. Open `LellaTouchApp.pro` in Qt Creator and run it
3. Upload the sketch to the Arduino and plug it in before starting the app

Tables used: `PROMOTION (ID_PROMO, ID_PRODUIT, DESCRIPTION, REMISE, DATE_DEBUT, DATE_FIN)` and `PRODUIT (ID_PRODUIT, NOM, ...)`.

Built with Qt 6.7 (Widgets, Sql, Charts, PrintSupport, SerialPort), C++17, Oracle through ODBC, an Arduino Uno and an I2C LCD.
