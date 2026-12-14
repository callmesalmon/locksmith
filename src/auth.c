#include <stdio.h>
#include <string.h>

#include "auth.h"
#include "password.h"
#include "cli_msg.h"
#include "crypto.h"

static MasterPassword mpa;

/**** Lower level creation/verification functions ****/

int master_password_correct(MasterPassword master_pass) {
    if (!strcmp(master_pass.password, "")) {
        return 0;
    }

    if (crypto_pwhash_str_verify(
            master_pass.hash,
            master_pass.password,
            (unsigned long long) strlen(master_pass.password)) != 0) {
        return 0;
    }

    return 1;
}

int create_master_password(char master_password[MAX_STRING_LEN], char master_password_retype[MAX_STRING_LEN]) {
    if (strcmp(master_password, master_password_retype) != 0)
        return -1;

    char master_password_hash[MAX_HASH_LEN];

    if (crypto_pwhash_str(master_password_hash,
                          master_password, (unsigned long long) strlen(master_password),
                          crypto_pwhash_OPSLIMIT_INTERACTIVE,
                          crypto_pwhash_MEMLIMIT_INTERACTIVE) != 0) {
        return -1;
    }

    mpa.fptr = fopen(LOCKSMITH_MASTER_PASSW_FILE, "wb");
    fwrite(master_password_hash, 1, MAX_HASH_LEN, mpa.fptr);
    fclose(mpa.fptr);

    return 0;
}

/**** Creation/Verification input functions ****/

int create_master_password_input() {
    char master_password[MAX_STRING_LEN];
    char master_password_retype[MAX_STRING_LEN];

    printf("Create master password: ");
    get_string_secret(master_password);

    printf("Retype master password: ");
    get_string_secret(master_password_retype);

    int result = create_master_password(master_password, master_password_retype);
    if (result == -1) {
        cli_error_die(result, "Passwords don't match!\n");
    }

    return 0;
}

int verify_master_password_input() {
    fread(mpa.hash, 1, MAX_HASH_LEN, mpa.fptr);

    printf("Master password: ");
    get_string_secret(mpa.password);

    if (!master_password_correct(mpa)) {
        cli_error_die(-1, "Wrong password!\n");
    }

    fclose(mpa.fptr);

    return 0;
}

/**** Authentication entry point ****/

int auth_master_password() {
    mpa.fptr = fopen(LOCKSMITH_MASTER_PASSW_FILE, "rb");
    if (mpa.fptr == NULL) {
        return create_master_password_input();
    }

    return verify_master_password_input();
}
