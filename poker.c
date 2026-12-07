/**
 * @file poker.c
 * @author Jacob, Devin, Kevin
 * @brief Small program to run a poker game in the terminal
 * @version 1.0
 * @date 2026-11-01
 *
 * @copyright Copyright (c) 2026
 *
 * rules based off of https://officialpokerrules.com
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <locale.h>
#endif

#define FONT_RED "\x1b[31m"
#define FONT_BOLD "\x1b[1m"
#define FONT_GREEN "\x1b[32m"
#define FONT_YELLOW "\x1b[33m"
#define FONT_CYAN "\x1b[36m"
#define FONT_RESET "\x1b[0m"


typedef struct {
    char suit;  // suit of card
    char value; // value of card
} Card;

typedef struct {
    Card array[52];  // card deck
    size_t deck_idx; // index of last delt card
} CardDeck;

typedef struct {
    Card player_cards[2]; // cards
    int balance;          // coin balance
    int bet;              // current bet for bet round
    int total_bet;        // total bet in overall round
    int in_play;          // if not folded
    int player_id;        // id
    char player_name[8];  // name
} Player;

typedef struct {
    int round;          // round number
    int num_players;    // number of players STILL in game
    int button_idx;     // idx of button player
    int bet_round;      // bet round number
    int pool;           // total of player's total_bets
    int current_player; // current player idx in betting round
    int last_raised;    // last raised player idx in betting round
    int to_call;        // highest bid by player in betting round
    Card Dealer[5];     // dealer's cards
} GameParams;

const char SPACE100[] = "                                                      "
                        "                                             ";

void init_deck(CardDeck* a);
void init_card(Card* a);
void init_player(Player* a, int idx);
void init_param(GameParams* a);
void printcard(Card a);
int isAlphabetOnly(char str[]);
void empty_stdin(void);
int hand_rankings(Player* a, GameParams* d);
void bettinground(Player PlayerArray[], GameParams* Params);
int place_bet(Player PlayerArray[], GameParams* Params, int idx);
int num_in_play(Player PlayerArray[], int num_players);
void shuffle(CardDeck* a);
void print_game(
    Player PlayerArray[], GameParams* Params, char constr1[], char constr2[],
    int cards, int move_up
);
void betting_round_start(GameParams* a);
char* hand_name(int score);
void save_game(Player PlayerArray[], GameParams* Params);
void load_game(Player PlayerArray[], GameParams* Params);

/**
 * @brief Main function, includes the main game itself
 * Will continue to loop in main game loop until only a single player remains
 */
/**
 * @brief Main function, includes the main game itself
 * Will continue to loop in main game loop until only a single player remains
 */
int main(void) {
    // Sets console to display UTF-8 characters, works for Windows/Linux
    #ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    #else
    setlocale(LC_ALL, "en_US.UTF-8");
    #endif

    // Initializes General game paramater object, and player array
    GameParams Params;
    init_param(&Params);
    Player PlayerArray[10];
    srand(time(NULL));
    rand(); // flushes first call which is weirdly predictable

    // General info for user
    printf(
        FONT_RED FONT_BOLD
        "\n>>>>\n-NOTE:\n-Please enlarge your terminal before playing, the game will "
        "malfunction if the terminal window is too small\n<<<<\n" FONT_RESET
    );
    printf("\n\nDo you need to read the rules? Y for yes, anything else for no\n-> ");
    char check1; // garbage string just for this first check
    scanf(" %c", &check1);
    empty_stdin();
    if (check1 == 'Y') {
        printf(
            "Read the rules here:\nGeneral Rules-> "
            "https://beginnerpoker.com/holdem/rules.html\nHand Rankings-> "
            "https://beginnerpoker.com/fundamentals/hand-rankings.html\n\n"
        );
    }

    // Load game
    printf("\nLoad saved game? Y for yes, anything else for no\n-> ");
    char load_choice;
    scanf(" %c", &load_choice);
    empty_stdin();
    if (load_choice == 'Y') {
        load_game(PlayerArray, &Params);
    }
    // This runs if not loading a game
    // Section asks user how many players will play, and their names
    else {
        do {
            // user input loop, loops until correct input or invalid type error hit
            printf("How many Players will be playing? Input an integer from 2-10\n-> ");
            if (!scanf(" %d", &Params.num_players)) {
                // runs if user inputs an invalid type (eg spaces, or non-numeric characters)
                printf(FONT_RED "Invalid type input" FONT_RESET "\n");
                exit(102);
            }
            empty_stdin();
            // checks for valid number entered
            if (Params.num_players > 1 && Params.num_players < 11) {
                break;
            } else {
                // runs if number is invalid
                printf(
                    FONT_RED "Invalid input, please input a valid number between "
                            "1-10" FONT_RESET "\n"
                );
            }
        } while (1);

        // Name section
        printf("%d players\n", Params.num_players);
        printf("\n\nPre-Assign names? Y for yes, anything else for no\n-> ");
        char check2; // garbage string just for this second check
        scanf(" %c", &check2);
        empty_stdin();
        Params.button_idx = rand() % Params.num_players;
        char namearray[10][6] = { // mainly used for testing purposes (or if user is lazy)
            "Adam",
            "Bob",
            "Tim",
            "Emily",
            "James",
            "Ash",
            "Shay",
            "Jack",
            "Mary",
            "Cindy"
        };
        // Auto assigns names if user entered 'Y'
        for (int i = 0; i < Params.num_players; i++) { // initilizes all players
            Player a;
            init_player(&a, i);
            PlayerArray[i] = a;
            if (check2 == 'Y') {
                strcpy(PlayerArray[i].player_name, namearray[i]);
            }
        }
        // User Assigned Name section
        if (check2 != 'Y') {
            for (int i = 0; i < Params.num_players; i++) {
                while(1) {
                    char temp[6]; // temp string to check if its valid
                    printf(
                        "\nEnter Player %d's name (5 characters or less, letters "
                        "only, no spaces)\n-> ",
                        PlayerArray[i].player_id
                    );
                    // https://stackoverflow.com/questions/1247989/how-do-you-allow-spaces-to-be-entered-using-scanf - restricts spaces instead
                    if (!scanf(" %5[^\n]", temp)) { // This handles all invalid inputs, and inputs that failed to assign to temp
                        // is it possible to fail this?
                        printf(FONT_RED "Invalid type input" FONT_RESET "\n");
                        exit(104);
                    } else {
                        empty_stdin();
                        // this removes all characters left over in the scanf
                        if (isAlphabetOnly(temp)) {
                            // checks if input is only characters a-z;A-Z
                            strcpy(PlayerArray[i].player_name, temp);
                            break;
                        }
                        // Below will only run if above check fails
                        printf(
                            FONT_RED "Invalid type input" FONT_RESET
                                    " - failed alphabet only test\n"
                        );
                    }
                }
            }
        }
    }

    // final object initialization
    CardDeck Deck; // main game deck
    init_deck(&Deck);
    int load_round = 1; // first round check for if you loaded the game, 0 all other rounds
    // Game start
    printf("\n\n\n\n" FONT_GREEN "Game Start!" FONT_RESET "\n\n\n");
    while(1) { // main game loop

        // remove players who cant play
        Player temp_array[Params.num_players];
        int added_players = 0;
        for (int i = 0; i < Params.num_players; i++) {
            if (PlayerArray[i].balance > 1) {
                temp_array[added_players] = PlayerArray[i];
                added_players++;
            } else {
                printf(
                    FONT_RED "Player %s Elimated!" FONT_RESET "\n",
                    PlayerArray[i].player_name
                );
                if (Params.button_idx == i) {
                    Params.button_idx = i-1; // fixes button skipping players if the current button player gets eliminated
                }
            }
        }

        // all players remaining
        Params.num_players = added_players;
        for (int i = 0; i < Params.num_players; i++) {
            PlayerArray[i] = temp_array[i];
            // reasign temp to main array
        }

        // win condition check, only 1 player remaining
        if (Params.num_players <= 1) { // <Win Condition>
            break;
        }

        // Save Game check, only runs on
        if (Params.round && !load_round) {
            printf(
                "Save and quit? Y for yes, anything else to keep playing\n-> "
            ); // Ask to save
            char save_choice;
            scanf(" %c", &save_choice);
            empty_stdin();
            if (save_choice == 'Y') {
                save_game(PlayerArray, &Params);
                // this break escapes the main game loop
                break;
            }
        }

        // setup for next round
        Params.pool = 0; // reset pool
        for (int i = 0; i < 4; i++) {
            shuffle(&Deck); // just so its really shuffled lol
        }
        // Passes button and resets deck idx if not the first round
        if (Params.round) {
            Params.button_idx = (Params.button_idx + 1) % Params.num_players; // pass the button (starting player) to the right if not the first round
            Deck.deck_idx = 0; // reset deck idx
        }
        // Deals cards to all remaining players, and resets their per-round variables
        for (int i = 0; i<Params.num_players; i++) {
            PlayerArray[i].player_cards[0] = Deck.array[Deck.deck_idx];
            Deck.deck_idx += 1;
            PlayerArray[i].player_cards[1] = Deck.array[Deck.deck_idx];
            Deck.deck_idx += 1;
            PlayerArray[i].in_play = 1; // resets everyone left to be in play for the next betting round
            PlayerArray[i].bet = 0;
            PlayerArray[i].total_bet = 0;
        }

        // first round of betting- button and person to right of button need to
        // bid atleast 2 and 1 respectively
        Params.bet_round = 1;
        print_game(PlayerArray, &Params, "", "", 0, 0);
        bettinground(PlayerArray, &Params);

        // Check inbetween rounds to see if theres still at least 2 players in play
        if (num_in_play(PlayerArray, Params.num_players) > 1) {
            for (int i = 0; i < 3; i++) { // the flop, deals 3 face-up cards
                Params.Dealer[i] = Deck.array[Deck.deck_idx];
                Deck.deck_idx += 1;
            }
            // 2nd Betting round
            Params.bet_round = 2;
            bettinground(PlayerArray, &Params);
            if (num_in_play(PlayerArray, Params.num_players) > 1) {
                Params.Dealer[3] = Deck.array[Deck.deck_idx]; // 4th dealer card
                Deck.deck_idx += 1;

                // betting round 3
                Params.bet_round = 3;
                bettinground(PlayerArray, &Params);
                if (num_in_play(PlayerArray, Params.num_players) > 1) {
                    Params.Dealer[4] = Deck.array[Deck.deck_idx]; // 5th, last dealer card
                    Deck.deck_idx += 1;

                    // betting round 4, last betting round
                    Params.bet_round = 4;
                    print_game(PlayerArray, &Params, "", "", 1, 1);
                    bettinground(PlayerArray, &Params);
                }
            }
        }
        // removes last players shown cards
        print_game(PlayerArray, &Params, "", "", 0, 1);
        printf("\n\n\n\n\n");

        // Determine Round Winner
        printf(
            FONT_CYAN "Round Over!" FONT_RESET
                      "\n\nEnter any letter to reveal winner!\n-> "
        );
        char garbs;
        scanf(" %c", &garbs);
        empty_stdin();
        printf("- - - - - - - - - - - - - - - - - - - - - - - - - -\n\n");
        // checks if only 1 player in-play, if so gives them the pool -- does not show cards of the winning player
        if (num_in_play(PlayerArray, Params.num_players) == 1) {
            for (int i = 0; i<Params.num_players; i++) { // cycles to winner
                if (PlayerArray[i].in_play) {
                    PlayerArray[i].balance += Params.pool;
                    printf(
                        "\n" FONT_GREEN "Player %s wins this round! They won "
                        "%d chips" FONT_RESET "\n",
                        PlayerArray[i].player_name,
                        Params.pool
                    );
                }
            }
        }
        // More than two players are in play, decide who wins
        else {
            int player_scores[10] = {0}; // scores of all players in play- 0 if player is not in play
            int winners[10] = {0}; // saves idx of the decided winners
            int highestscore = 0; // highest hand score of the round
            int num_highest = 1; // number of people that have the highest hand score

            // prints dealer cards
            printf(FONT_CYAN "Dealer's Cards:" FONT_RESET " ");
            for (int k = 0; k<5; k++) {
                printcard(Params.Dealer[k]);
            }
            printf("\n");

            // iterates through all players in play, and prints their cards
            for (int k = 0; k < Params.num_players; k++) {
                if (PlayerArray[k].in_play) {
                    // saves all players hand scores
                    // all folded players are 0 anyways so they dont matter - this method preserves idx
                    player_scores[k] = hand_rankings(&PlayerArray[k], &Params);

                    // prints player cards and hand name
                    printf(
                        "%s's (P%d) Cards: ",
                        PlayerArray[k].player_name,
                        PlayerArray[k].player_id
                    );
                    printcard(PlayerArray[k].player_cards[0]);
                    printcard(PlayerArray[k].player_cards[1]);
                    int score = hand_rankings(&PlayerArray[k], &Params);
                    printf("      %s", hand_name(score));
                    printf("\n");
                }
            }
            // finds the highest hand score and the number of people with that score
            for (int k = 0; k < Params.num_players; k++) {
                if (player_scores[k] >= highestscore) {
                    if (highestscore == player_scores[k]) {
                        num_highest++;
                    } else {
                        highestscore = player_scores[k];
                        num_highest = 1;
                    }
                }
            }
            // iterates through list to save all of the players with the highest hand score
            int n = 0;
            for (int k = 0; k < Params.num_players; k++) {
                if (highestscore == player_scores[k]) {
                    winners[n] = k; // save idx for later
                    n++;
                    if (n == num_highest) {
                        break;
                    }
                }
            }
            // Iterates through list to find the first winner to direct left of button player.
            // This is used to settle ties
            int indx_after_button = 15; // index of winner with the tie break
            // ^ base value set as random number above 10 (max possible num of players)
            for (int k = 0; k < Params.num_players; k++) {
                int current_player = (Params.button_idx + 1 + k) % Params.num_players; // iterates through from left of button
                int match = 0;
                for (int i = 0; i < num_highest; i++) {
                    if (current_player == winners[i]) {
                        match = 1;
                        break;
                    }
                }
                if (match) {
                    indx_after_button = current_player;
                    break;
                }
            }
            // Error handling if tie break idx not set
            if (indx_after_button == 15) {
                printf("idx not matched");
                exit(192);
            }

            // apply winnings
            int avg_winnings = Params.pool / num_highest; // all winners recieve this
            int extra = Params.pool % num_highest; // tie break recieves any in extra
            for (int k = 0; k < num_highest; k++) {
                int total_earned = 0;
                if (winners[k] == indx_after_button) {
                    total_earned = avg_winnings + extra;
                } else {
                    total_earned = avg_winnings;
                }
                PlayerArray[winners[k]].balance += total_earned;
                // prints if multiple users tied
                if (num_highest != 1) {
                    printf(
                        "\n" FONT_YELLOW
                        "Player %d (%s) Tied! They won %d chips." FONT_RESET
                        "\nHand: %s\n",
                        PlayerArray[winners[k]].player_id,
                        PlayerArray[winners[k]].player_name,
                        total_earned,
                        hand_name(player_scores[winners[k]])
                    );
                }
                // single winner
                else {
                    printf(
                        "\n" FONT_GREEN
                        "Player %d (%s) Won! They earn %d chips." FONT_RESET
                        "\nHand: %s\n",
                        PlayerArray[winners[k]].player_id,
                        PlayerArray[winners[k]].player_name,
                        total_earned,
                        hand_name(player_scores[winners[k]])
                    );
                }
            }
        }

        // User input to delay next round start
        printf("\n\nEnter any letter to continue\n-> ");
        char garb;
        scanf(" %c", &garb);
        empty_stdin();
        printf("\n\n\n\n\n\n\n");

        // increment round variables
        Params.round += 1;
        // If first round after starting program, sets load round to 0
        if (load_round == 1) {
            load_round = 0;
        }
        }

    // Game End
    if (Params.num_players == 1) { // Checks if game was ended by save quitting, if not prints Game Winner
        printf(
            "\n\n\n" FONT_YELLOW
            "Game Over! Last Player standing, %s (P%d) Wins!" FONT_RESET "\n",
            PlayerArray[0].player_name,
            PlayerArray[0].player_id
        );
    }
    return 0;
}

/**
 * @brief Initilizes a CardDeck a with base values
 * @param a A Deck of Cards, with idx of 0-51
 * Made by: Devin
 */
void init_deck(CardDeck *a) {
    char order[] = "23456789TJQKA";
    char suits[] = "HDCS";
    a->deck_idx = 0;
    for (int i = 0; i < 52; i++) {
        Card b;
        init_card(&b);
        a->array[i] = b;
        a->array[i].suit = suits[i / 13];
        a->array[i].value = order[i % 13];
    }
}

/**
 * @brief Initilizes a Card a with base values
 * @param a A Card, with empty char values
 */
void init_card(Card *a) {

    a->suit = '\0';
    a->value = '\0';
}

/**
 * @brief Initilizes a Player a with base values
 * @param a A Player object to be initilized
 * @param idx Player ID value, no ids can match
 */
void init_player(Player *a, int idx) {
    a->balance = 500;
    a->bet = 0;
    a->total_bet = 0;
    a->in_play = 1;
    a->player_id = idx + 1;
    Card null_card;
    init_card(&null_card);
    a->player_name[0] = '\0';
    a->player_cards[0] = null_card;
    a->player_cards[1] = null_card;
}

/**
 * @brief Initilizes Game Paramaters a with base values
 * @param a Struct of values critical for the game
 */
void init_param(GameParams *a) {
    a->bet_round = 0;
    a->button_idx = 0;
    a->current_player = -1;
    a->num_players = 0;
    a->pool = 0;
    a->round = 0;
    a->last_raised = 0;
    a->to_call = 0;
}

/**
 * @brief Prints a card, in form [SV] where S is the suit and V is the value
 */
void printcard(Card a) {
    char suit[10] = "";
    switch (a.suit) {
        case 'H':
            strcpy(suit, "\u2665");
            printf(FONT_RED);
            break;
        case 'D':
            strcpy(suit, "\u2666");
            printf(FONT_RED);
            break;
        case 'C':
            strcpy(suit, "\u2663");
            break;
        case 'S':
            strcpy(suit, "\u2660");
            break;
    }
    if (a.value == 'T') {
        printf("[%s%s] ", suit, "10");
    } else {
        printf("[%s%c] ", suit, a.value);
    }
    printf(FONT_RESET);
}

/**
 * @brief Returns true if the passed str has only alphabet characters
 * @param str String to be checked
 * found at: https://www.tutorialkart.com/c-programming/how-to-check-if-a-string-contains-only-alphabets-in-c/
 */
int isAlphabetOnly(char str[]) {
    int i = 0;
    while (str[i] != '\0') {
        if (!isalpha(str[i])) {
            return 0; // Non-alphabet character found
        }
        i++;
    }
    return 1; // String contains only alphabets
}

/**
 * @brief Removes all leftover characters in buffer from scanf
 */
void empty_stdin (void) {
    int c = getchar();
    while (c != '\n' && c != EOF)
        c = getchar();
}

/**
 * @brief The entire current betting round
 *
 * @param PlayerArray Array of players
 * @param Params General game paramaters
 */
void bettinground(Player PlayerArray[], GameParams *Params) {
    Params->to_call = 0; // bet amount
    Params->last_raised = Params->button_idx;  // idx of person who last raised
    int first_bidder = 1;
    if (Params->bet_round == 1) {
        // printf("First round\n%d button_idx, %d button-1 idx\n\n", button_idx, (button_idx-1+num_players) % num_players);
        PlayerArray[Params->button_idx].balance -= 2;
        PlayerArray[Params->button_idx].bet = 2;
        PlayerArray[(Params->button_idx-1+Params->num_players)%Params->num_players].balance -= 1;
        PlayerArray[(Params->button_idx-1+Params->num_players)%Params->num_players].bet = 1;
        // had an issue here of negative indexes, adding num_players fixed this.
        Params->pool += 3;
        Params->to_call = 2;
    }
    betting_round_start(Params); // prints a nice thing showing the start of the betting round
    int i = 0; // iterator
    i = (Params->button_idx + 1) % Params->num_players;
    while (i != Params->last_raised && num_in_play(PlayerArray, Params->num_players) > 1) {
        // returns bet placed. also updates player by .in_play if folded, and to_call by bet if raised
        if (first_bidder) {  // makes sure the button player gets to bid
            Params->last_raised = i;
            first_bidder = 0;
        }
        if (PlayerArray[i].in_play) {
            Params->current_player = i;
            char constcr1[80];
            char constcr2[] = "Enter a single character to continue";
            snprintf(
                constcr1,
                80,
                "Player %d (%s) Are you ready?.",
                PlayerArray[Params->current_player].player_id,
                PlayerArray[Params->current_player].player_name
            );
            print_game(
                PlayerArray,
                Params,
                constcr1,
                constcr2,
                0,
                12 + Params->num_players
            );
            char garbage_char;
            if (!scanf(" %c", &garbage_char)) {
                exit(102);
            }
            empty_stdin();
            Params->pool += place_bet(PlayerArray, Params, i);
        }
        i = (i + 1) % Params->num_players;
    }
    for (int i = 0; i < Params->num_players; i++) {
        PlayerArray[i].total_bet += PlayerArray[i].bet;
        PlayerArray[i].bet = 0;
    }
}

/**
 * @brief Asks for user input, places and assigns user bet for betting round
 *
 * @param PlayerArray Array of players
 * @param Params General game paramaters
 * @param idx current player
 * @return int bet made
 */
int place_bet(Player PlayerArray[], GameParams *Params, int idx) {
    int bid = 0;
    int player_input;
    int difference;
    int invalid_trigger = 0;
    difference = Params->to_call - PlayerArray[Params->current_player].bet;
    // set bid amount, limited by min bid and balance
    // update in play if not playing this round
    // return bid amount to add to pool
    while (1) {
        int all_in_trigger = 0;
        if (PlayerArray[Params->current_player].balance >= difference) {
            if (PlayerArray[Params->current_player].balance == difference) {
                char constcr1[80];
                char constcr2[] = "To Fold, bid <<-1>>.";

                // https://stackoverflow.com/questions/804288/creating-c-formatted-strings-not-printing-them
                snprintf(
                    constcr1,
                    80,
                    "Select an Option: To Call (match current bid) bid <<%d>>.",
                    difference
                );
                print_game(PlayerArray, Params, constcr1, constcr2, 1, 1);
            } else {
                char constcr1[80];
                char constcr2[100];
                // https://stackoverflow.com/questions/804288/creating-c-formatted-strings-not-printing-them
                snprintf(
                    constcr1,
                    80,
                    "Select an Option: To Call (match current bid) bid <<%d>>.",
                    difference
                );
                snprintf(
                    constcr2,
                    100,
                    "To Raise, bid between <<%d-%d>>. - To Fold, bid <<-1>>.",
                    (difference) + 1,
                    PlayerArray[Params->current_player].balance
                );
                print_game(PlayerArray, Params, constcr1, constcr2, 1, 1);
            }
        } else {
            char constcr1[] =
                FONT_RED "You are too Poor to match current call" FONT_RESET;
            char constcr2[80];
            snprintf(
                constcr2,
                80,
                "You can either fold (bid <<-1>>) or go All-In (bid <<%d>>)",
                PlayerArray[Params->current_player].balance
            );
            all_in_trigger = 1;
            print_game(PlayerArray, Params, constcr1, constcr2, 1, 1);
        }
        if (invalid_trigger) {
            printf(
                "%s\r            " FONT_RED "<Invalid Option>" FONT_RESET
                "\r-> ",
                SPACE100
            );
        } else {
            printf("%s\r-> ", SPACE100);
        }

        if (!scanf(" %d", &player_input)) {
            printf(FONT_RED "Invalid type input" FONT_RESET "\n");
            exit(102);
        }
        empty_stdin();
        if (player_input == -1) { // fold
            printf("\x1b[A");
            printf("-> ");
            PlayerArray[Params->current_player].in_play = 0;
            bid = 0;
            break;
        } else if (
            player_input > difference &&
            player_input <= PlayerArray[Params->current_player].balance
        ) { // raise
            printf("\x1b[A");
            printf("-> ");
            Params->last_raised = idx;
            PlayerArray[Params->current_player].bet =
                player_input + PlayerArray[Params->current_player].bet;
            Params->to_call = PlayerArray[Params->current_player].bet;
            bid = player_input;
            break;
        } else if (
            player_input == difference ||
            (all_in_trigger &&
             player_input == PlayerArray[Params->current_player].balance)
        ) { // call OR all in if cant call
            printf("\x1b[A");
            printf("-> ");
            PlayerArray[Params->current_player].bet =
                player_input + PlayerArray[Params->current_player].bet;
            bid = player_input;
            break;
        } else { // invalid option
            // this stupid invalid trigger caused a lot of pain to add
            invalid_trigger = 1;
        }
    }
    PlayerArray[Params->current_player].balance -= bid;
    return bid;
}

/**
 * @brief Returns number of players that are still in play
 *
 * @param PlayerArray Array of Players
 * @param num_players Number of Players in Array
 * @return int number of players active in current round
 */
int num_in_play(Player PlayerArray[], int num_players) {
    int total = 0;
    for (int i = 0; i < num_players; i++) {
        if (PlayerArray[i].in_play == 1) {
            total++;
        }
    }
    return total;
}

/**
 * @brief Shuffles the deck using  Fisher-Yates shuffle
 *
 * @param a CardDeck a
 *Made by Devin
 */
void shuffle(CardDeck *a) {
    for (int i = 0; i < 52; i++) {
        int random_spot = rand() % 52;
        Card temp = a->array[i];
        a->array[i] = a->array[random_spot];
        a->array[random_spot] = temp;
    }
}

/**
 * @brief Handles 90% of the printing of the game, all in one place for nice formating
 *
 * @param PlayerArray Array of Players
 * @param Params Game Paramaters
 * @param constr1 Question string 1
 * @param constr2 Question string 2
 * @param cards Bool to print player cards or not
 * @param move_up int deciding if you override previous prints or not, and by
 * how many lines up (0=no override, 1= override, 2+ = how many lines of
 * override)
 */
void print_game(Player PlayerArray[], GameParams *Params, char constr1[], char constr2[], int cards, int move_up) {
    // LISTEN. I KNOW THIS SUCKS
    // I KNOW
    // however, this stupid thing still works the way I want so HA
    if (move_up) {
        int num_up = 13 + Params->num_players;
        if (move_up > 2) {
            num_up = move_up;
        }
        printf("\x1b[%dA", num_up);
    }
    printf(
        "%s\r" FONT_CYAN "Round Number %d" FONT_RESET "\n",
        SPACE100,
        Params->round + 1
    );
    printf("%s\r", SPACE100);
    for (int i = 0; i<Params->num_players; i++) {
        char is_button[8] = "       ";
        char is_folded[12] = "\0";
        char is_single_digit = '\0';
        char name_length_spaces[5] = "\0";
        if (Params->button_idx == i) {
            strcpy(is_button, "BUTTON ");
        }
        if (!PlayerArray[i].in_play) {
            strcpy(is_folded, "    FOLDED!");
        }
        if (PlayerArray[i].player_id < 10) {
            is_single_digit = ' ';
        }
        if (strlen(PlayerArray[i].player_name) < 5) {
            for (size_t k = 0; k < 5-strlen(PlayerArray[i].player_name); k++) {
                name_length_spaces[k] = ' ';
            }
            name_length_spaces[5 - strlen(PlayerArray[i].player_name)] = '\0';
        }
        int inPool = 0;
        inPool = PlayerArray[i].bet + PlayerArray[i].total_bet;
        if (Params->current_player == i) {
            printf(
                "%s\r%sPlayer %d%c (%s)%s - " FONT_GREEN
                "Balance: [%d]" FONT_RESET " - in" FONT_YELLOW
                "Pool: %d" FONT_RESET "  -  "
                "Bet: %d    " FONT_CYAN "!<CURRENT PLAYER>!" FONT_RESET "\n",
                SPACE100,
                is_button,
                PlayerArray[i].player_id,
                is_single_digit,
                PlayerArray[i].player_name,
                name_length_spaces,
                PlayerArray[i].balance,
                inPool,
                PlayerArray[i].bet
            );
        } else {
            if (strlen(is_folded) > 5) {
                printf(
                    "%s\r%sPlayer %d%c (%s)%s - " FONT_GREEN
                    "Balance: [%d]" FONT_RESET " - in" FONT_YELLOW
                    "Pool: %d" FONT_RESET "     "
                    "           " FONT_RED "%s" FONT_RESET "\n",
                    SPACE100,
                    is_button,
                    PlayerArray[i].player_id,
                    is_single_digit,
                    PlayerArray[i].player_name,
                    name_length_spaces,
                    PlayerArray[i].balance,
                    inPool,
                    is_folded
                );
            } else {
                printf(
                    "%s\r%sPlayer %d%c (%s)%s - " FONT_GREEN
                    "Balance: [%d]" FONT_RESET " - in" FONT_YELLOW
                    "Pool: %d" FONT_RESET "  -  "
                    "Bet: %d\n",
                    SPACE100,
                    is_button,
                    PlayerArray[i].player_id,
                    is_single_digit,
                    PlayerArray[i].player_name,
                    name_length_spaces,
                    PlayerArray[i].balance,
                    inPool,
                    PlayerArray[i].bet
                );
            }
        }
    }
    printf("\033[3D");
    printf("   \n%s\r", SPACE100);
    printf(
        "\n%s\r" FONT_CYAN "Betting Round %d" FONT_RESET "\n",
        SPACE100,
        Params->bet_round
    );
    printf(
        "%s\r" FONT_YELLOW "Pool: %d" FONT_RESET "\n", SPACE100, Params->pool
    );

    if (Params->bet_round == 1 && Params->to_call == 2) {
        char first_bet[] =
            "  <Button last rose, however they stil get to bid> ";
        printf(
            "%s\rLast Raised: Player %d (%s) - %d chips%s\n",
            SPACE100,
            PlayerArray[Params->button_idx].player_id,
            PlayerArray[Params->button_idx].player_name,
            PlayerArray[Params->button_idx].bet,
            first_bet
        );
    } else {
        printf(
            "%s\rLast Raised: Player %d (%s) - %d chips\n",
            SPACE100,
            PlayerArray[Params->last_raised].player_id,
            PlayerArray[Params->last_raised].player_name,
            PlayerArray[Params->last_raised].bet
        );
    }
    printf(
        "\r%s\n%s\r" FONT_CYAN "DEALER CARDS:" FONT_RESET " ",
        SPACE100,
        SPACE100
    );
    if (Params->bet_round > 1) {
        int dealer_cards = 3;
        if (Params->bet_round == 3) {
            dealer_cards = 4;
        } else if (Params->bet_round == 4) {
            dealer_cards = 5;
        }
        for (int i = 0; i <dealer_cards ; i++) {
            printcard(Params->Dealer[i]);
        }
    }
    printf("\n%s\r" FONT_CYAN "YOUR CARDS:" FONT_RESET " ", SPACE100);
    if (cards) {
        printcard(PlayerArray[Params->current_player].player_cards[0]);
        printcard(PlayerArray[Params->current_player].player_cards[1]);
    }
    printf("\n%s\n", SPACE100);            // empty space
    printf("%s\r%s\n", SPACE100, constr1); // question line 1
    printf("%s\r%s\n", SPACE100, constr2); // question line 2
    printf("%s\r-> ", SPACE100);           // answer line
}

/**
 * @brief Prints a nice thing showing a new betting round has started
 *
 * @param a Game Paramaters
 */
void betting_round_start(GameParams *a) {
    printf("\x1b[%dA", a->num_players + 13);
    for (int i = 0; i<a->num_players + 14; i++) {
        printf("\r%s\n", SPACE100);
    }
    int half = (a->num_players + 20) / 2;
    printf("\x1b[%dA", half);
    printf(
        "        " FONT_CYAN "<ROUND %d>" FONT_RESET "\n\n    " FONT_CYAN
        "<<BETTING ROUND %d>>" FONT_RESET "\n\n        <" FONT_YELLOW
        "Pool: %d" FONT_RESET ">",
        a->round + 1,
        a->bet_round,
        a->pool
    );
    for (int i = 0; i < half - 3; i++) {
        printf("\n");
    }
    printf("Enter any letter to continue\n-> ");
    char garb;
    scanf(" %c", &garb);
    empty_stdin();
    printf("\x1b[%dA", a->num_players + 13);
    for (int i = 0; i < a->num_players + 14; i++) {
        printf("\r%s\n", SPACE100);
    }
}

/**
 * @brief Looks for 5 cards in a row
 *
 * @param have have[5] is 1 if we have a 5, 0 if we don't.
 * @return int Gives back the TOP card of the straight, or 0 if theres not one.
 * Made by Kevin
 */
int find_straight(int have[15]) {
    // Try each possible top card, from ace (14) down to 5.
    for (int top = 14; top >= 5; top--) {
        int in_a_row = 0;

        // Count how many of the 5 cards (top, top-1, top-2, top-3, top-4) we have.
        for (int down = 0; down < 5; down++) {
            int number = top - down;
            if (number == 1) {
                number = 14; // the ace can also be low: A-2-3-4-5
            }
            if (have[number] == 1) {
                in_a_row++;
            }
        }

        if (in_a_row == 5) {
            return top;
        }
    }
    return 0; // no straight
}

/**
 * @brief Gives the players best hand a score. Bigger score = better hand.
 *
 * @param a Current Player
 * @param d Game Paramater d (for flop cards)
 * @return int Score of hand, from 10000-100000, highest being the best hand
 * Made by Kevin
 */
int hand_rankings(Player* a, GameParams* d) {
    char order[] = "23456789TJQKA"; // weakest to strongest (spot + 2 = the card's number)
    char suits[] = "HDCS"; // Card suit

    int number[7] = {0}; // the 7 cards as numbers (2 to 14)
    char suit[7];        // the 7 cards suits

    //  Get the 7 cards: 2 from the player and 5 from the dealer.
    for (int card = 0; card < 7; card++) {
        char letter;

        if (card < 2) {
            letter = a->player_cards[card].value;
            suit[card] = a->player_cards[card].suit;
        } else {
            letter = d->Dealer[card - 2].value; // dealer cards start at 0, so -2
            suit[card] = d->Dealer[card - 2].suit;
        }

        // Turn the letter into a number.
        for (int spot = 0; spot < 13; spot++) {
            if (letter == order[spot]) {
                number[card] = spot + 2;
            }
        }
    }

    //  Count the cards. count[9] = how many 9s we have. have[9] = 1 if we have a 9.
    int count[15] = {0};
    int have[15] = {0};
    for (int card = 0; card < 7; card++) {
        count[number[card]]++;
        have[number[card]] = 1;
    }

    //  Check for a flush (5 or more cards of the same suit).
    int flush = 0;             // 1 if we have a flush
    int flush_have[15] = {0};  // the numbers we have in the flush suit
    int flush_high = 0;        // the biggest card in the flush

    for (int which_suit = 0; which_suit < 4; which_suit++) {
        int how_many = 0;
        for (int card = 0; card < 7; card++) {
            if (suit[card] == suits[which_suit]) {
                how_many++;
            }
        }

        if (how_many >= 5) {
            flush = 1;
            for (int card = 0; card < 7; card++) {
                if (suit[card] == suits[which_suit]) {
                    flush_have[number[card]] = 1;
                    if (number[card] > flush_high) {
                        flush_high = number[card];
                    }
                }
            }
        }
    }

    // Check for straights.
    int straight_top = find_straight(have);  // 5 in a row, any suits
    int straight_flush_top = 0;              // 5 in a row, all the same suit
    if (flush == 1) {
        straight_flush_top = find_straight(flush_have);
    }

    // Check for four of a kind, three of a kind, and pairs (biggest cards first).
    int four = 0;       // the card we have four of (0 = none)
    int three = 0;      // the card we have three of (0 = none)
    int pairs = 0;      // how many pairs we have
    int high_pair = 0;  // bigger pair
    int low_pair = 0;   // smaller pair

    for (int value = 14; value >= 2; value--) {
        if (count[value] >= 4) {
            four = value;
        } else if (count[value] == 3 && three == 0) {
            three = value;
        } else if (count[value] >= 2) {
            // a pair (a second three of a kind counts as a pair too)
            pairs++;
            if (pairs == 1) {
                high_pair = value;
            }
            if (pairs == 2) {
                low_pair = value;
            }
        }
    }
    // Checking  the hands from best to worst
    // The first one that fits is the answer.
    // The score is hand number * 10000 + main card * 100 + second card. A higher hand number always wins. The cards only break ties.


    // Royal flush: a straight flush with an ace on top
    if (straight_flush_top == 14) {
        return 10 * 10000;
    }
    // Straight flush
    if (straight_flush_top > 0) {
        return 9 * 10000 + straight_flush_top * 100;
    }
    //  Four of a kind
    if (four > 0) {
        return 8 * 10000 + four * 100;
    }
    // Full house (three of a kind + a pair)
    if (three > 0 && pairs >= 1) {
        return 7 * 10000 + three * 100 + high_pair;
    }
    // Flush
    if (flush == 1) {
        return 6 * 10000 + flush_high * 100;
    }
    //  Straight
    if (straight_top > 0) {
        return 5 * 10000 + straight_top * 100;
    }
    // Three of a kind
    if (three > 0) {
        return 4 * 10000 + three * 100;
    }
    // Two pair
    if (pairs >= 2) {
        return 3 * 10000 + high_pair * 100 + low_pair;
    }
    // One pair
    if (pairs == 1) {
        return 2 * 10000 + high_pair * 100;
    }

    // High card: the score is just our biggest card
    int highest = 0;
    for (int card = 0; card < 7; card++) {
        if (number[card] > highest) {
            highest = number[card];
        }
    }
    return 1 * 10000 + highest * 100;
}


/**
 * @brief Turns the score back into the hand's name to print it.
 *
 * @param score player's best hand score
 * @return char* string of the hand name
 */
char* hand_name(int score) {
    int hand = score / 10000; // the hand number is the front of the score

    if (hand == 10) {return "Royal flush";}
    if (hand == 9) {return "Straight flush";}
    if (hand == 8) {return "Four of a kind";}
    if (hand == 7) {return "Full house";}
    if (hand == 6) {return "Flush";}
    if (hand == 5) {return "Straight";}
    if (hand == 4) {return "Three of a kind";}
    if (hand == 3) {return "Two pair";}
    if (hand == 2) {return "One pair";}
    return "High card";
}

/**
 * @brief Saves game between rounds
 *
 * @param PlayerArray Array of Players still in the game
 * @param Params Game paramaters
 */
void save_game(Player PlayerArray[], GameParams* Params) {
    FILE* file = fopen("poker_save.txt", "w");
    if (file == NULL) {
        printf("Could not save game.\n");
        return;
    }

    fprintf(
        file,
        "%d %d %d\n",
        Params->num_players,
        Params->round,
        Params->button_idx
    );

    for (int i = 0; i < Params->num_players; i++) {
        fprintf(
            file,
            "%d %s %d\n",
            PlayerArray[i].player_id,
            PlayerArray[i].player_name,
            PlayerArray[i].balance
        );
    }

    fclose(file);
    printf("Saved game to poker_save.txt!\n");
}


/**
 * @brief Loads saved game
 *
 * @param PlayerArray Array of Players still in the game
 * @param Params Game paramaters
 */
void load_game(Player PlayerArray[], GameParams* Params) {
    FILE* file = fopen("poker_save.txt", "r");
    if (file == NULL) {
        printf("No save file found.\n");
        return;
    }

    int saved_players = 0;
    fscanf(
        file, "%d %d %d", &saved_players, &Params->round, &Params->button_idx
    );

    if (saved_players < 2 || saved_players > 10) {
        printf("Invalid save file data.\n");
        fclose(file);
        return;
    }

    Params->num_players = saved_players;

    for (int i = 0; i < Params->num_players; i++) {
        init_player(&PlayerArray[i], i);
        fscanf(
            file,
            "%d %7s %d",
            &PlayerArray[i].player_id,
            PlayerArray[i].player_name,
            &PlayerArray[i].balance
        );
    }

    fclose(file);
    printf("Loaded saved game!\n");
}