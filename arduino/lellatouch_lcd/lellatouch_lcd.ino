#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Initialisation de l'écran LCD I2C à l'adresse 0x27 (16 colonnes, 2 lignes)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Tableau pour stocker les produits (nom, catégorie, recommandation)
struct Product {
  String name;
  String category;
  String recommendation;
};

Product products[12]; // Maximum 12 produits
int productCount = 0; // Nombre de produits reçus
int currentIndex = 0; // Index du produit actuellement affiché

void setup() {
  // Initialisation du port série à 57600 bauds (même débit que Qt)
  Serial.begin(57600);

  // Initialisation de l'écran LCD
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Pret...");

  // Envoie un message initial à Qt pour confirmer la connexion
  Serial.println("Arduino connecté et prêt !");
}

void loop() {
  // Vérifier si des données sont disponibles sur le port série
  if (Serial.available() > 0) {
    String command = Serial.readStringUntil('\n');
    command.trim();

    // Si la commande commence par "DATA:"
    if (command.startsWith("DATA:")) {
      // Extraire la liste des données
      String dataList = command.substring(5); // Enlever "DATA:"
      productCount = 0;
      currentIndex = 0;

      // Découper la liste en produits individuels
      int startIndex = 0;
      int sepIndex = dataList.indexOf(';');
      while (sepIndex != -1 && productCount < 12) {
        String productData = dataList.substring(startIndex, sepIndex);
        parseProductData(productData, productCount);
        productCount++;
        startIndex = sepIndex + 1;
        sepIndex = dataList.indexOf(';', startIndex);
      }
      // Ajouter le dernier produit
      if (startIndex < dataList.length()) {
        parseProductData(dataList.substring(startIndex), productCount);
        productCount++;
      }

      // Afficher le premier produit
      displayProduct();
    }
    // Si la commande est "NEXT"
    else if (command == "NEXT") {
      // Passer au produit suivant
      if (productCount > 0) {
        currentIndex = (currentIndex + 1) % productCount;
        displayProduct();
      }
    }
    // Si la commande commence par "CATEGORY:"
    else if (command.startsWith("CATEGORY:")) {
      // Extraire la catégorie
      String category = command.substring(9);
      Serial.println("Catégorie reçue : " + category);
      // Pour l'instant, on ne fait rien avec la catégorie, mais on peut l'utiliser si nécessaire
    }
  }
}

void parseProductData(String data, int index) {
  // Découper les champs : nom,category,recommendation
  int firstComma = data.indexOf(',');
  int secondComma = data.indexOf(',', firstComma + 1);

  if (firstComma != -1 && secondComma != -1) {
    products[index].name = data.substring(0, firstComma);
    products[index].category = data.substring(firstComma + 1, secondComma);
    products[index].recommendation = data.substring(secondComma + 1);
  }
}

void displayProduct() {
  if (productCount == 0) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Aucun produit");
    Serial.println("Aucun produit");
    return;
  }

  // Afficher le produit actuel
  lcd.clear();
  lcd.setCursor(0, 0);
  // Tronquer le nom si trop long (LCD : 16 caractères max par ligne)
  String productName = products[currentIndex].name;
  if (productName.length() > 16) {
    productName = productName.substring(0, 16);
  }
  lcd.print(productName);

  // Afficher l'index du produit sur la deuxième ligne
  lcd.setCursor(0, 1);
  lcd.print("Produit ");
  lcd.print(currentIndex + 1);
  lcd.print("/");
  lcd.print(productCount);

  // Envoyer une confirmation à Qt
  Serial.println("Affiche : " + products[currentIndex].name);
}