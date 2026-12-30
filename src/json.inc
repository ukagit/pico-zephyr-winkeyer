static const char *json_bool(int v) { return v ? "true" : "false"; }

static int status_json(char *buf,size_t len)
{
    int route=atomic_get(&audio_route);
    return snprintk(buf,len,
        "{\"version\":\"" HAMLAB_VERSION "\",\"wpm\":%d,\"mode\":\"%s\","
        "\"tx\":%s,\"gp15_enabled\":%s,\"busy\":%s,\"key_down\":%s,"
        "\"tone\":%d,\"volume\":%d,\"sinevol\":%d,\"output\":\"%s\","
        "\"muted\":%s,\"winkey\":%s,\"oled_asleep\":%s,"
        "\"audio_master\":%s,\"oled_mode\":\"%s\","
        "\"interface\":\"%s\",\"ptt_line\":\"%s\",\"ptt\":%s,\"armed\":%s}",
        (int)atomic_get(&speed),atomic_get(&mode_b)?"B":"A",
        json_bool(atomic_get(&tx_enabled)),json_bool(1),
        json_bool(atomic_get(&active)),json_bool(atomic_get(&key_down)),
        (int)atomic_get(&pitch),(int)atomic_get(&volume_pct),(int)atomic_get(&sine_pct),
        route_name(route),
        json_bool(atomic_get(&muted)),json_bool(atomic_get(&connected)),
        json_bool(atomic_get(&oled_asleep)),
        json_bool(!atomic_get(&quiet_audio)),oled_state(),
        line_name(atomic_get(&key_line),true),line_name(atomic_get(&ptt_line),false),
        json_bool(atomic_get(&ptt_down)),json_bool(atomic_get(&br_armed)));
}
