#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

/**
 * @brief Displays the application's help menu to standard output.
 *
 * This function prints a formatted ASCII table listing all available
 * commands supported by the client application. The commands are
 * grouped by category (Session, Event Management, Reservations, 
 * Account, and Utilities) and include usage syntax and brief descriptions.
 *
 * @note This function is local and does not trigger any network communication.
 */
void print_help() {
    printf("\n");
    printf("+------------------------------------------------------------------------------+\n");
    printf("|                       EVENT BOOKING SYSTEM - HELP MENU                       |\n");
    printf("+------------------------------------------------------------------------------+\n");
    printf("| %-45s | %-28s |\n", "COMMAND & USAGE", "DESCRIPTION");
    printf("+------------------------------------------------------------------------------+\n");
    
    // --- SESSION COMMANDS ---
    printf("| %-45s | %-28s |\n", "login <UID> <password>", "Login or Register user");
    printf("| %-45s | %-28s |\n", "logout", "Logout current user");
    printf("| %-45s | %-28s |\n", "unregister", "Delete account and logout");
    printf("| %-45s | %-28s |\n", "exit", "Exit the application");
    printf("|                                               |                              |\n");

    // --- EVENT MANAGEMENT (Create/Manage) ---
    printf("| %-45s | %-28s |\n", "create <name> <file> <date> <seats>", "Create a new event");
    printf("| %-45s | %-28s |\n", "   (date format: DD-MM-YYYY HH:MM)", ""); 
    printf("| %-45s | %-28s |\n", "close <EID>", "Close an existing event");
    printf("| %-45s | %-28s |\n", "myevents (or mye)", "List events created by you");
    printf("|                                               |                              |\n");

    // --- RESERVATIONS & BROWSING ---
    printf("| %-45s | %-28s |\n", "list", "List all available events");
    printf("| %-45s | %-28s |\n", "show <EID>", "Show details of an event");
    printf("| %-45s | %-28s |\n", "reserve <EID> <#seats>", "Book seats for an event");
    printf("| %-45s | %-28s |\n", "myreservations (or myr)", "List your booked events");
    printf("|                                               |                              |\n");

    // --- ACCOUNT ---
    printf("| %-45s | %-28s |\n", "changePass <old_pass> <new_pass>", "Change your password");
    printf("|                                               |                              |\n");

    // --- UTILITIES ---
    printf("| %-45s | %-28s |\n", "whoami", "Show current local user info");
    printf("| %-45s | %-28s |\n", "help", "Show this help menu");

    printf("+------------------------------------------------------------------------------+\n");
    printf("\n");
}