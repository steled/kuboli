/* The voice trial (ADR 0029): what Kuboli does once the trial build heard a command. The
 * recognition itself runs on device 2 only (firmware/components/voice); here the UI's part. */
#include "assets/ui_icons.h"
#include "sim.h"

#define LISTENING "Ich höre zu …"

SIM_TEST(voice_listening)
{
    at(SCENE_T0 + 3600);
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    run_for(500);
    ui_voice_listening(true);
    run_for(500);
    EXPECT(find_text(LISTENING), "no listening bubble");
    /* a drawn microphone for children who cannot read yet (ADR 0029) */
    EXPECT(ui_debug_speech_icon() == &icon_mic_64, "the bubble shows no microphone");
    shot("voice-hoert-zu");
    run_for(7000); /* longer than a spoken line: while listening the bubble stays */
    EXPECT(find_text(LISTENING), "the listening bubble went while still listening");
    ui_voice_listening(false);
    run_for(1000);
    EXPECT(!find_text(LISTENING), "the listening bubble stays after listening");
}

SIM_TEST(voice_good_night_and_morning)
{
    at(SCENE_T0 + 3600);
    pet_state_t s = pet_with(15, 80, 80, 80, 80, false);
    set_pet(&s);
    run_for(500);
    ui_voice_command(PET_ACTION_GOOD_NIGHT);
    run_for(1500);
    EXPECT(ui_pet_state()->asleep, "\"good night\" did not put Kuboli to sleep");
    shot("voice-gute-nacht");
    ui_voice_command(PET_ACTION_GOOD_MORNING);
    run_for(1500);
    EXPECT(!ui_pet_state()->asleep, "\"good morning\" did not wake Kuboli");
    /* only the two commands: nothing else is done by voice */
    s = pet_with(15, 50, 80, 80, 80, false);
    set_pet(&s);
    ui_voice_command(PET_ACTION_FEED);
    run_for(500);
    EXPECT(ui_pet_state()->need[PET_NEED_SATIETY] == 50 * 1000, "a voice command fed Kuboli");
}
