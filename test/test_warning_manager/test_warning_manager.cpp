#include <unity.h>
#include "WarningManager.h"

static const int32_t MIN_LOW_RATE = 1000;

static WarningManager *mgr;

void setUp(void) {
    mgr = new WarningManager();
}

void tearDown(void) {
    delete mgr;
    mgr = nullptr;
}

// TC01 : état initial, aucun avertissement
void test_initial_state_no_warning(void) {
    TEST_ASSERT_FALSE(mgr->isWarning());
}

// TC02 : lowRatePower <= MIN_LOW_RATE -> jamais d'avertissement, même avec conso élevée
void test_low_rate_below_threshold_never_warns(void) {
    mgr->setPower(5000, 500);          // lowRate <= 1000
    TEST_ASSERT_FALSE(mgr->isWarning());
    mgr->setPower(99999, MIN_LOW_RATE); // lowRate == 1000, pas strictement >
    TEST_ASSERT_FALSE(mgr->isWarning());
}

// TC03 : conso <= lowRatePower -> pas d'avertissement
void test_consumption_not_exceeding_low_rate_no_warning(void) {
    mgr->setPower(2000, 2000);         // égalité, pas strictement >
    TEST_ASSERT_FALSE(mgr->isWarning());
    mgr->setPower(1500, 2000);         // conso < lowRate
    TEST_ASSERT_FALSE(mgr->isWarning());
}

// TC04 : franchissement du seuil -> avertissement une seule fois (one-shot)
void test_threshold_crossing_warns_once(void) {
    mgr->setPower(3000, 2000);         // franchissement
    TEST_ASSERT_TRUE(mgr->isWarning());  // première lecture -> true
    TEST_ASSERT_FALSE(mgr->isWarning()); // deuxième lecture -> false (notifySent = true)
    TEST_ASSERT_FALSE(mgr->isWarning()); // troisième lecture -> false
}

// TC05 : tant qu'on reste en haute conso, pas de nouvel avertissement
void test_staying_in_high_consumption_no_repeat_warning(void) {
    mgr->setPower(3000, 2000);         // franchissement
    TEST_ASSERT_TRUE(mgr->isWarning());  // notif consommée
    mgr->setPower(4000, 2000);         // toujours haute conso, pas de front montant
    TEST_ASSERT_FALSE(mgr->isWarning());
    mgr->setPower(5000, 3000);         // toujours haute conso
    TEST_ASSERT_FALSE(mgr->isWarning());
}

// TC06 : retour sous le seuil puis nouveau franchissement -> nouvel avertissement
void test_recrossing_threshold_warns_again(void) {
    mgr->setPower(3000, 2000);         // franchissement
    TEST_ASSERT_TRUE(mgr->isWarning());
    mgr->setPower(1500, 2000);         // retour sous le seuil
    TEST_ASSERT_FALSE(mgr->isWarning());
    mgr->setPower(3500, 2000);         // nouveau franchissement
    TEST_ASSERT_TRUE(mgr->isWarning());  // nouvelle notif
    TEST_ASSERT_FALSE(mgr->isWarning());
}

// TC07 : lowRatePower exactement à MIN_LOW_RATE (1000) -> pas d'avertissement (strictement >)
void test_low_rate_exactly_at_threshold_no_warning(void) {
    mgr->setPower(5000, MIN_LOW_RATE);
    TEST_ASSERT_FALSE(mgr->isWarning());
}

// TC08 : homeConsumption == lowRatePower -> pas d'avertissement (strictement >)
void test_consumption_equal_to_low_rate_no_warning(void) {
    mgr->setPower(2000, 2000);
    TEST_ASSERT_FALSE(mgr->isWarning());
}

// TC09 : valeurs négatives -> lowRate négatif n'est pas > 1000, pas d'avertissement
void test_negative_values_no_warning(void) {
    mgr->setPower(-100, -500);
    TEST_ASSERT_FALSE(mgr->isWarning());
    mgr->setPower(3000, -1);           // lowRate négatif
    TEST_ASSERT_FALSE(mgr->isWarning());
}

// TC10 : séquence mixte - franchissement, notif lue, puis conso qui baisse sous lowRate sans repasser
void test_mixed_sequence(void) {
    mgr->setPower(100, 500);           // rien (lowRate <= 1000)
    TEST_ASSERT_FALSE(mgr->isWarning());
    mgr->setPower(3000, 2000);         // franchissement
    TEST_ASSERT_TRUE(mgr->isWarning());
    mgr->setPower(2500, 2000);         // toujours au-dessus
    TEST_ASSERT_FALSE(mgr->isWarning());
    mgr->setPower(1800, 2000);         // repasse sous lowRate
    TEST_ASSERT_FALSE(mgr->isWarning());
    mgr->setPower(2200, 2000);         // nouveau franchissement
    TEST_ASSERT_TRUE(mgr->isWarning());
}

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;
    UNITY_BEGIN();
    RUN_TEST(test_initial_state_no_warning);
    RUN_TEST(test_low_rate_below_threshold_never_warns);
    RUN_TEST(test_consumption_not_exceeding_low_rate_no_warning);
    RUN_TEST(test_threshold_crossing_warns_once);
    RUN_TEST(test_staying_in_high_consumption_no_repeat_warning);
    RUN_TEST(test_recrossing_threshold_warns_again);
    RUN_TEST(test_low_rate_exactly_at_threshold_no_warning);
    RUN_TEST(test_consumption_equal_to_low_rate_no_warning);
    RUN_TEST(test_negative_values_no_warning);
    RUN_TEST(test_mixed_sequence);
    return UNITY_END();
}
