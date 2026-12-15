#pragma once
class Player
{
private:
    int health;
    int score;
    int coins;

public:
    Player(int initialHealth, int initialScore, int initialCoins);

    int getHealth() const;
    int getScore() const;
    int getCoins() const;

    void increaseHealth(int amount);
    void decreaseHealth(int amount);

    void increaseScore(int amount);

    void increaseCoins(int amount);
    void decreaseCoins(int amount);
};
