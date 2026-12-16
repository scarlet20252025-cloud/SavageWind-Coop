// (OBJANG) Angular velocity (world frame, rad/s) that turns quaternion a into b over dt seconds (x y z w): the
// relative rotation dq = b * conj(a) gives axis and angle 2 atan2(|v|, w); clamped at 30 rad/s to ignore jumps.
static void obj_angvel_from(const float a[4], const float b[4], double dt, float w[3]) {
    w[0] = w[1] = w[2] = 0.0f;
    if (!(dt > 0.001) || !isfinite(dt)) return;
    float ax = a[0], ay = a[1], az = a[2], aw = a[3], bx = b[0], by = b[1], bz = b[2], bw = b[3];
    float x = bw * (-ax) + bx * aw + by * (-az) - bz * (-ay);
    float y = bw * (-ay) - bx * (-az) + by * aw + bz * (-ax);
    float z = bw * (-az) + bx * (-ay) - by * (-ax) + bz * aw;
    float ww = bw * aw + bx * ax + by * ay + bz * az;
    if (ww < 0.0f) x = -x, y = -y, z = -z, ww = -ww;
    float s = sqrtf(x * x + y * y + z * z);
    if (!(s > 1e-6f) || !isfinite(s)) return;
    float ang = 2.0f * atan2f(s, ww);
    float k = ang / (s * (float)dt);
    if (!(k > 0.0f) || !isfinite(k)) return;
    if (ang / (float)dt > 30.0f) k = 30.0f / s;
    w[0] = x * k, w[1] = y * k, w[2] = z * k;
}
// (OBJANG) Rotate q0 forward by the axis-angle w * lead (shortest arc) into out (normalised).
static void obj_rot_lead(const float q0[4], const float w[3], float lead, float out[4]) {
    float wm = sqrtf(w[0] * w[0] + w[1] * w[1] + w[2] * w[2]);
    float ang = wm * lead;
    if (!(ang > 1e-5f) || !isfinite(ang)) {
        memcpy(out, q0, 4 * sizeof(float));
        return;
    }
    float ax = w[0] / wm, ay = w[1] / wm, az = w[2] / wm;
    float s = sinf(ang * 0.5f), c = cosf(ang * 0.5f);
    float dx = ax * s, dy = ay * s, dz = az * s, dw = c;
    float qx = q0[0], qy = q0[1], qz = q0[2], qw = q0[3];
    float x = dw * qx + dx * qw + dy * qz - dz * qy;
    float y = dw * qy - dx * qz + dy * qw + dz * qx;
    float z = dw * qz + dx * qy - dy * qx + dz * qw;
    float ww = dw * qw - dx * qx - dy * qy - dz * qz;
    float n2 = x * x + y * y + z * z + ww * ww;
    if (!(n2 > 1e-8f) || !isfinite(n2)) {
        memcpy(out, q0, 4 * sizeof(float));
        return;
    }
    float inv = 1.0f / sqrtf(n2);
    out[0] = x * inv, out[1] = y * inv, out[2] = z * inv, out[3] = ww * inv;
}

// Remote body follower. Arrival age includes time buffered at the host, but not
// link transit. Never integrate a stale velocity indefinitely across packet loss.
typedef struct {
    uint64_t sample, frame;
    uint16_t gen;
    uint8_t pid;
    float pos[3], vel[3], rot[4], spin[3], correction[3], delay;
} ObjectMotion;

static float object_lead(float age, float delay, const float vel[3]) {
    float v2 = vel[0]*vel[0] + vel[1]*vel[1] + vel[2]*vel[2];
    return fminf(fminf(age + delay, 0.15f), 1.25f / sqrtf(fmaxf(1, v2)));
}

static void object_follow(ObjectMotion *m, const CoopObject *o, uint64_t sample, uint64_t now,
                          float age, float delay, float vel[3], float to[3], float q[4], float spin[3]) {
    float dt = now > m->frame ? (float)((now - m->frame) / 1e9) : 0;
    bool reset = !m->sample || sample < m->sample || o->pid != m->pid || o->gen != m->gen ||
                 dt > 0.20f || sample - m->sample > 350000000ull;
    bool fresh = reset || sample != m->sample;
    if (reset) {
        *m = (ObjectMotion){.gen = o->gen, .pid = o->pid, .delay = delay};
    } else if (fresh) {
        m->delay += (delay - m->delay) * 0.20f;
    }
    float lead = object_lead(age, m->delay, vel);
    float drive = fminf(1, fmaxf(0, (0.20f - age) / 0.10f));
    float decay = expf(-dt * 22);
    float error2 = 0, speed2 = 0, dot = 0;
    for (int i = 0; i < 3; i++) {
        to[i] = o->pos[i] + vel[i] * lead;
        speed2 += vel[i] * vel[i];
        dot += vel[i] * m->vel[i];
        if (fresh && !reset) m->correction[i] = m->pos[i] + m->vel[i] * dt - to[i];
        error2 += m->correction[i] * m->correction[i];
    }
    // Discontinuities, stops and reversals must not drag a box through a wall.
    if (speed2 < 0.0025f || dot < 0 || error2 > 1.5f * 1.5f) {
        memset(m->correction, 0, sizeof m->correction);
        if (error2 > 1.5f * 1.5f) reset = true;
    }
    if (fresh) {
        memset(m->spin, 0, sizeof m->spin);
        if (!reset && sample > m->sample + 12000000ull)
            obj_angvel_from(m->rot, o->rot, (sample - m->sample) / 1e9, m->spin);
        memcpy(m->rot, o->rot, sizeof m->rot);
        m->sample = sample;
    }
    float omega = sqrtf(m->spin[0]*m->spin[0] + m->spin[1]*m->spin[1] + m->spin[2]*m->spin[2]);
    float angular_lead = fminf(fminf(age + m->delay, 0.08f), 0.60f / fmaxf(1, omega));
    obj_rot_lead(o->rot, m->spin, angular_lead, q);
    for (int i = 0; i < 3; i++) {
        m->correction[i] *= decay;
        to[i] += m->correction[i];
        m->pos[i] = to[i];
        m->vel[i] = vel[i] *= drive;
        spin[i] = m->spin[i] * drive;
    }
    m->frame = now;
}
