#pragma once
typedef struct { float pos[3], v[3]; uint64_t stamp; int source; } PoseMotion;
// Filter only coherent velocity. Turnarounds, new owners, stops and packet
// gaps discard momentum. Prediction is bounded in both distance and time.
static void pose_step(PoseMotion *m, float p[3], uint64_t stamp, int source, double age) {
    if (stamp != m->stamp || source != m->source) {
        float dt = stamp > m->stamp ? (float)((stamp-m->stamp)*1e-9) : 0;
        float v[3] = {0}, speed2 = 0, dot = 0;
        if (m->stamp && source == m->source && dt >= .009f && dt <= .18f) {
            for (int j=0;j<3;j++) {
                v[j] = (p[j]-m->pos[j])/dt;
                speed2 += v[j]*v[j];
                dot += v[j]*m->v[j];
            }
        }
        float keep = dot > 0 ? expf(-dt*23) : 0;
        for (int j=0;j<3;j++) {
            m->v[j] = speed2 > .25f && speed2 < 225 ? v[j]*(1-keep)+keep*m->v[j] : 0;
            m->pos[j] = p[j];
        }
        m->stamp = stamp;
        m->source = source;
    }
    float speed = sqrtf(m->v[0]*m->v[0]+m->v[1]*m->v[1]+m->v[2]*m->v[2]);
    float lead = fminf(fminf(.075f, fmaxf(0,(float)age)), .45f/fmaxf(1,speed));
    for (int j=0;j<3;j++) p[j] += lead*m->v[j];
}
