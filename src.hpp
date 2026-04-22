// Implementation for Problem 050 - 恶魔轮盘 (ACMOJ 3028)
// Header-only implementation of the required GameState and related types.

#pragma once

#include <exception>

class InvalidOperation : public std::exception {
public:
    const char* what() const noexcept override {
        return "invalid operation";
    }
};

// Equipment information for a player
struct PlayInfo {
    int dummyCount = 0;
    int magnifierCount = 0;
    int converterCount = 0;
    int cageCount = 0;
};

class GameState {
public:
    enum class BulletType { Live, Blank };
    enum class ItemType { Dummy, Magnifier, Converter, Cage };

    GameState()
        : currentPlayer_(0), hp_{5, 5}, liveCount_(0), blankCount_(0),
          knownTop_(false), knownTopType_(BulletType::Blank) {
        cageActive_[0] = cageActive_[1] = false;
        cageUsedThisTurn_[0] = cageUsedThisTurn_[1] = false;
    }

    // Operations (all except useCage receive the top bullet info pre-action)
    void fireAtOpponent(BulletType topBulletBeforeAction) {
        if (!consumeBullet(topBulletBeforeAction)) {
            // If no bullets, the driver should supply; but we guard anyway.
            return;
        }

        int opponent = currentPlayer_ ^ 1;
        if (topBulletBeforeAction == BulletType::Live) {
            --hp_[opponent];
        }

        // This action ends the turn regardless of outcome
        endTurnWithPossibleCage();
    }

    void fireAtSelf(BulletType topBulletBeforeAction) {
        if (!consumeBullet(topBulletBeforeAction)) {
            return;
        }

        if (topBulletBeforeAction == BulletType::Live) {
            --hp_[currentPlayer_];
            // Live shot at self ends the turn
            endTurnWithPossibleCage();
        } else {
            // Blank: continue the same turn (do nothing to turn state)
        }
    }

    void useDummy(BulletType topBulletBeforeUse) {
        PlayInfo &pi = players_[currentPlayer_];
        if (pi.dummyCount <= 0) {
            throw InvalidOperation();
        }
        // Consume item
        --pi.dummyCount;
        // Consume the next bullet and reveal its type (knowledge after consumption resets)
        consumeBullet(topBulletBeforeUse);
    }

    void useMagnifier(BulletType topBulletBeforeUse) {
        PlayInfo &pi = players_[currentPlayer_];
        if (pi.magnifierCount <= 0) {
            throw InvalidOperation();
        }
        --pi.magnifierCount;
        // Reveal next bullet type
        knownTop_ = true;
        knownTopType_ = topBulletBeforeUse;
    }

    void useConverter(BulletType topBulletBeforeUse) {
        PlayInfo &pi = players_[currentPlayer_];
        if (pi.converterCount <= 0) {
            throw InvalidOperation();
        }
        --pi.converterCount;
        // Reveal and flip the top bullet type (without consuming)
        // Adjust counts accordingly and update known top.
        if (topBulletBeforeUse == BulletType::Live) {
            if (liveCount_ > 0) {
                --liveCount_;
                ++blankCount_;
            }
            knownTopType_ = BulletType::Blank;
        } else {
            if (blankCount_ > 0) {
                --blankCount_;
                ++liveCount_;
            }
            knownTopType_ = BulletType::Live;
        }
        knownTop_ = true;
    }

    void useCage() {
        PlayInfo &pi = players_[currentPlayer_];
        if (pi.cageCount <= 0) {
            throw InvalidOperation();
        }
        if (cageUsedThisTurn_[currentPlayer_]) {
            // Same turn duplicate use is illegal
            throw InvalidOperation();
        }
        --pi.cageCount;
        cageActive_[currentPlayer_] = true;
        cageUsedThisTurn_[currentPlayer_] = true;
    }

    // Supply interfaces
    void reloadBullets(int liveCount, int blankCount) {
        liveCount_ = liveCount;
        blankCount_ = blankCount;
        // Upon reloading, previous knowledge about the top bullet is no longer valid
        knownTop_ = false;
    }

    void reloadItem(int playerId, ItemType item) {
        PlayInfo &pi = players_[playerId == 0 ? 0 : 1];
        switch (item) {
            case ItemType::Dummy: ++pi.dummyCount; break;
            case ItemType::Magnifier: ++pi.magnifierCount; break;
            case ItemType::Converter: ++pi.converterCount; break;
            case ItemType::Cage: ++pi.cageCount; break;
        }
    }

    // Query interfaces
    double nextLiveBulletProbability() const {
        if (knownTop_) {
            return (knownTopType_ == BulletType::Live) ? 1.0 : 0.0;
        }
        int total = liveCount_ + blankCount_;
        if (total <= 0) return 0.0;
        return static_cast<double>(liveCount_) / static_cast<double>(total);
    }

    double nextBlankBulletProbability() const {
        if (knownTop_) {
            return (knownTopType_ == BulletType::Blank) ? 1.0 : 0.0;
        }
        int total = liveCount_ + blankCount_;
        if (total <= 0) return 0.0;
        return static_cast<double>(blankCount_) / static_cast<double>(total);
    }

    // End condition: return -1 if not finished; otherwise winner id (0/1)
    int winnerId() const {
        if (hp_[0] <= 0 && hp_[1] > 0) return 1;
        if (hp_[1] <= 0 && hp_[0] > 0) return 0;
        return -1;
    }

private:
    // Consume the top bullet with the specified type.
    // Resets knowledge about the next bullet.
    bool consumeBullet(BulletType t) {
        if (t == BulletType::Live) {
            if (liveCount_ <= 0) return false;
            --liveCount_;
        } else {
            if (blankCount_ <= 0) return false;
            --blankCount_;
        }
        // After consumption, the next bullet becomes unknown again.
        knownTop_ = false;
        return true;
    }

    // Handle end-of-turn with possible cage cancel
    void endTurnWithPossibleCage() {
        if (cageActive_[currentPlayer_]) {
            // Cancel this end-of-turn once, then deactivate
            cageActive_[currentPlayer_] = false;
            return;
        }
        // Properly switch turns; reset per-turn flags for the next player
        currentPlayer_ ^= 1;
        // Starting a new player's turn: their per-turn cage-use flag resets
        cageUsedThisTurn_[currentPlayer_] = false;
        // Clear any cageActive from the player who just ended turn (safety).
        cageActive_[currentPlayer_ ^ 1] = false;
    }

private:
    // Players
    PlayInfo players_[2];

    // Turn and HP
    int currentPlayer_; // 0 or 1
    int hp_[2];

    // Bullets pool counts
    int liveCount_;
    int blankCount_;

    // Knowledge about the next bullet
    bool knownTop_;
    BulletType knownTopType_;

    // Cage state
    bool cageActive_[2];
    bool cageUsedThisTurn_[2];
};

