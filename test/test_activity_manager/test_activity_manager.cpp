#include <unity.h>
#include <ctime>
#include "ActivityManager.h"

extern "C" void set_mock_time(time_t t);

static const time_t T0 = 1000000;
static const int32_t TIMETOLIVE = 1800;
static const int32_t MIN_POWER = 10;

static ActivityManager *mgr;

void setUp(void) {
    set_mock_time(T0);
    mgr = new ActivityManager();
}

void tearDown(void) {
    delete mgr;
    mgr = nullptr;
}

// TC01 : à l'initialisation, le gestionnaire est actif (dans la fenêtre TIMETOLIVE)
void test_initial_state_is_active(void) {
    set_mock_time(T0);
    TEST_ASSERT_TRUE(mgr->isActive());
}

// TC02 : une production supérieure au seuil rend immédiatement actif (timeStamp = 0)
void test_high_production_makes_active(void) {
    set_mock_time(T0);
    mgr->setProductionPower(50);
    TEST_ASSERT_TRUE(mgr->isActive());
    // même après un long délai, reste actif car timeStamp == 0
    set_mock_time(T0 + 100000);
    TEST_ASSERT_TRUE(mgr->isActive());
}

// TC03 : la production chute sous le seuil -> démarre le timer, reste actif dans la fenêtre
void test_low_production_starts_inactive_timer_but_still_active(void) {
    set_mock_time(T0);
    mgr->setProductionPower(50);          // actif (timeStamp = 0)
    set_mock_time(T0 + 10);
    mgr->setProductionPower(5);           // chute sous le seuil -> timeStamp = T0+10
    TEST_ASSERT_TRUE(mgr->isActive());    // encore dans la fenêtre
}

// TC04 : après TIMETOLIVE depuis la chute sous le seuil, devient inactif
void test_inactive_after_timetolive_from_low_production(void) {
    set_mock_time(T0);
    mgr->setProductionPower(50);
    set_mock_time(T0 + 10);
    mgr->setProductionPower(5);           // timeStamp = T0+10
    set_mock_time(T0 + 10 + TIMETOLIVE); // exactement à la limite
    TEST_ASSERT_TRUE(mgr->isActive());    // now <= timeStamp + TIMETOLIVE (égalité)
    set_mock_time(T0 + 10 + TIMETOLIVE + 1); // dépasse la limite
    TEST_ASSERT_FALSE(mgr->isActive());
}

// TC05 : un mouvement rend actif même si le timer de production a expiré
void test_movement_reactivates(void) {
    set_mock_time(T0);
    mgr->setProductionPower(50);
    set_mock_time(T0 + 10);
    mgr->setProductionPower(5);                          // timeStamp = T0+10
    set_mock_time(T0 + 10 + TIMETOLIVE + 100);           // production expirée
    TEST_ASSERT_FALSE(mgr->isActive());
    mgr->setDeviceMoved(true);                           // movedStamp = now
    TEST_ASSERT_TRUE(mgr->isActive());
}

// TC06 : après TIMETOLIVE depuis le dernier mouvement, redevient inactif (si production aussi inactive)
void test_inactive_after_movement_timetolive_expires(void) {
    set_mock_time(T0);
    mgr->setProductionPower(50);
    set_mock_time(T0 + 10);
    mgr->setProductionPower(5);                          // timeStamp = T0+10
    set_mock_time(T0 + 10 + TIMETOLIVE + 100);           // production expirée
    mgr->setDeviceMoved(true);                           // movedStamp = T0+10+TIMETOLIVE+100
    set_mock_time(T0 + 10 + TIMETOLIVE + 100 + TIMETOLIVE); // limite mouvement
    TEST_ASSERT_TRUE(mgr->isActive());                   // égalité -> actif
    set_mock_time(T0 + 10 + TIMETOLIVE + 100 + TIMETOLIVE + 1);
    TEST_ASSERT_FALSE(mgr->isActive());
}

// TC07 : une augmentation de puissance restant <= seuil ne réinitialise pas le timer
void test_power_increase_below_threshold_does_not_reset_timer(void) {
    set_mock_time(T0);
    mgr->setProductionPower(50);
    set_mock_time(T0 + 10);
    mgr->setProductionPower(5);                          // timeStamp = T0+10
    set_mock_time(T0 + 10 + 100);
    mgr->setProductionPower(8);                          // augmente mais <= 10 -> ne touche pas timeStamp
    set_mock_time(T0 + 10 + TIMETOLIVE + 1);             // dépasse la limite originale
    TEST_ASSERT_FALSE(mgr->isActive());                  // le timer n'a pas été réinitialisé
}

// TC08 : une puissance exactement au seuil (10W) est traitée comme <= seuil (démarre le timer)
void test_power_exactly_at_threshold_starts_timer(void) {
    set_mock_time(T0);
    mgr->setProductionPower(50);
    set_mock_time(T0 + 10);
    mgr->setProductionPower(MIN_POWER);                  // == 10 -> démarre le timer
    set_mock_time(T0 + 10 + TIMETOLIVE + 1);
    TEST_ASSERT_FALSE(mgr->isActive());
}

// TC09 : setDeviceMoved(false) ne modifie pas movedStamp
void test_moved_false_does_nothing(void) {
    set_mock_time(T0);
    mgr->setProductionPower(50);
    set_mock_time(T0 + 10);
    mgr->setProductionPower(5);                          // timeStamp = T0+10
    set_mock_time(T0 + 10 + TIMETOLIVE + 100);           // production expirée
    TEST_ASSERT_FALSE(mgr->isActive());
    mgr->setDeviceMoved(false);                          // ne doit rien changer
    TEST_ASSERT_FALSE(mgr->isActive());
}

// TC10 : plusieurs mouvements successifs repoussent la fenêtre d'activité
void test_multiple_movements_extend_activity(void) {
    set_mock_time(T0);
    mgr->setProductionPower(50);
    set_mock_time(T0 + 10);
    mgr->setProductionPower(5);                          // timeStamp = T0+10
    set_mock_time(T0 + 10 + TIMETOLIVE + 100);           // production expirée
    TEST_ASSERT_FALSE(mgr->isActive());
    mgr->setDeviceMoved(true);                           // movedStamp = now
    set_mock_time(T0 + 10 + TIMETOLIVE + 100 + 1000);
    mgr->setDeviceMoved(true);                           // repousse movedStamp
    set_mock_time(T0 + 10 + TIMETOLIVE + 100 + 1000 + TIMETOLIVE); // limite du 2e mouvement
    TEST_ASSERT_TRUE(mgr->isActive());
    set_mock_time(T0 + 10 + TIMETOLIVE + 100 + 1000 + TIMETOLIVE + 1);
    TEST_ASSERT_FALSE(mgr->isActive());
}

// TC11 : retour à une production > seuil après inactivité réactive immédiatement
void test_high_production_reactivates_after_inactive(void) {
    set_mock_time(T0);
    mgr->setProductionPower(50);
    set_mock_time(T0 + 10);
    mgr->setProductionPower(5);
    set_mock_time(T0 + 10 + TIMETOLIVE + 100);
    TEST_ASSERT_FALSE(mgr->isActive());
    mgr->setProductionPower(30);                         // > seuil -> timeStamp = 0
    TEST_ASSERT_TRUE(mgr->isActive());
    set_mock_time(T0 + 10 + TIMETOLIVE + 100 + 999999);  // bien plus tard
    TEST_ASSERT_TRUE(mgr->isActive());                   // toujours actif (timeStamp == 0)
}

// TC12 : production nulle (0W) en partant de 0 -> ne démarre pas de timer (pas de baisse)
void test_zero_to_zero_does_nothing(void) {
    set_mock_time(T0);
    mgr->setProductionPower(0);                          // power == productionPower (0) -> rien
    set_mock_time(T0 + TIMETOLIVE + 1);                  // dépasse la fenêtre initiale
    // timeStamp vaut toujours T0 (init), donc now > T0 + TIMETOLIVE -> inactif
    TEST_ASSERT_FALSE(mgr->isActive());
}

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;
    UNITY_BEGIN();
    RUN_TEST(test_initial_state_is_active);
    RUN_TEST(test_high_production_makes_active);
    RUN_TEST(test_low_production_starts_inactive_timer_but_still_active);
    RUN_TEST(test_inactive_after_timetolive_from_low_production);
    RUN_TEST(test_movement_reactivates);
    RUN_TEST(test_inactive_after_movement_timetolive_expires);
    RUN_TEST(test_power_increase_below_threshold_does_not_reset_timer);
    RUN_TEST(test_power_exactly_at_threshold_starts_timer);
    RUN_TEST(test_moved_false_does_nothing);
    RUN_TEST(test_multiple_movements_extend_activity);
    RUN_TEST(test_high_production_reactivates_after_inactive);
    RUN_TEST(test_zero_to_zero_does_nothing);
    return UNITY_END();
}
