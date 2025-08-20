#include <stdio.h>
#include <math.h>
#include <string.h>
#include <unistd.h>
#include <portaudio.h>
#include <stdlib.h>

#define screen_width 60
#define screen_height 22

#define SAMPLE_RATE 44100
#define FRAMES_PER_BUFFER 256
#define NUM_CHANNELS 1

const float theta_spacing = 0.07;
const float phi_spacing = 0.02;
const float R1 = 1;
const float R2 = 2;
const float K2 = 5;

float audio_energy = 0.0;
float bass_energy = 0.0;
float smoothed_energy = 0.0;
float peak_energy = 0.0;

#define HISTORY_SIZE 4096
float audio_history[HISTORY_SIZE];
int history_index = 0;

static int audioCallback(const void *inputBuffer, void *outputBuffer,
                        unsigned long framesPerBuffer,
                        const PaStreamCallbackTimeInfo* timeInfo,
                        PaStreamCallbackFlags statusFlags,
                        void *userData) {
    float *in = (float*)inputBuffer;
    (void) outputBuffer;
    
    if (inputBuffer == NULL) {
        return paContinue;
    }
    
    float sum = 0.0;
    float bass_sum = 0.0;
    
    for (int i = 0; i < framesPerBuffer; i++) {
        float sample = in[i];
        sum += sample * sample;
        
        audio_history[history_index] = sample;
        history_index = (history_index + 1) % HISTORY_SIZE;
    }
    
    int zero_crossings = 0;
    float prev = audio_history[0];
    for (int i = 1; i < HISTORY_SIZE; i++) {
        if ((prev < 0 && audio_history[i] >= 0) || 
            (prev >= 0 && audio_history[i] < 0)) {
            zero_crossings++;
        }
        prev = audio_history[i];
    }
    
    float zero_crossing_rate = (float)zero_crossings / HISTORY_SIZE;
    bass_energy = fmax(0.0, 1.0 - zero_crossing_rate * 10.0);
    
    float instant_energy = sqrt(sum / framesPerBuffer);
    
    smoothed_energy = smoothed_energy * 0.7 + instant_energy * 0.3;
    
    if (smoothed_energy > peak_energy) {
        peak_energy = smoothed_energy;
    } else {
        peak_energy *= 0.9999;
    }
    
    if (peak_energy > 0.01) {
        audio_energy = smoothed_energy / peak_energy;
    } else {
        audio_energy = 0.0;
    }
    
    return paContinue;
}

void render_frame(float A, float B, float distortion, float size_mod) {
    float cosA = cos(A), sinA = sin(A);
    float cosB = cos(B), sinB = sin(B);
    
    const float K1 = screen_width * K2 * 3 / (8 * (R1 + R2));
    
    char output[screen_width][screen_height];
    float zbuffer[screen_width][screen_height];
    
    memset(output, ' ', screen_width * screen_height);
    memset(zbuffer, 0, screen_width * screen_height * sizeof(float));
    
    float R1_mod = R1 * size_mod;
    float R2_mod = R2 * size_mod;
    
    for (float theta = 0; theta < 2 * M_PI; theta += theta_spacing) {
        float costheta = cos(theta), sintheta = sin(theta);
        
        float theta_distorted = theta + distortion * sin(theta * 3);
        float costheta_d = cos(theta_distorted);
        float sintheta_d = sin(theta_distorted);
        
        for(float phi = 0; phi < 2 * M_PI; phi += phi_spacing) {
            float cosphi = cos(phi), sinphi = sin(phi);
            
            float phi_distorted = phi + distortion * sin(phi * 2);
            float cosphi_d = cos(phi_distorted);
            float sinphi_d = sin(phi_distorted);
            
            float circlex = R2_mod + R1_mod * costheta_d;
            float circley = R1_mod * sintheta_d;
            
            float x = circlex * (cosB * cosphi_d + sinA * sinB * sinphi_d)
                - circley * cosA * sinB; 
            float y = circlex * (sinB * cosphi_d - sinA * cosB * sinphi_d)
                + circley * cosA * cosB;
            float z = K2 + cosA * circlex * sinphi_d + circley * sinA;
            float ooz = 1 / z;
            
            int xp = (int)(screen_width / 2 + K1 * ooz * x);
            int yp = (int)(screen_height / 2 - K1 * ooz * y);
            
            float L = cosphi * costheta * sinB - cosA * costheta * sinphi -
                sinA * sintheta + cosB * (cosA * sintheta - costheta * sinA * sinphi);
            
            if (L > 0) {
                if (xp >= 0 && xp < screen_width && yp >= 0 && yp < screen_height) {
                    if(ooz > zbuffer[xp][yp]) {
                        zbuffer[xp][yp] = ooz;
                        int luminance_index = (int)(L * 8);
                        if (luminance_index > 11) luminance_index = 11;
                        if (luminance_index < 0) luminance_index = 0;
                        output[xp][yp] = ".,-~:;=!*#$@"[luminance_index];
                    }
                }
            }
        }
    }
    
    printf("\x1b[2J\x1b[H");
    
    printf("Audio Level: [");
    int bar_width = 30;
    int filled = (int)(audio_energy * bar_width);
    for (int i = 0; i < bar_width; i++) {
        if (i < filled) {
            printf("=");
        } else {
            printf(" ");
        }
    }
    printf("] Bass: %.2f\n", bass_energy);
    
    for (int j = 0; j < screen_height; j++) {
        for (int i = 0; i < screen_width; i++) {
            putchar(output[i][j]);
        }
        putchar('\n');
    }
}

int main() {
    PaStream *stream;
    PaError err;
    
    err = Pa_Initialize();
    if (err != paNoError) {
        printf("PortAudio error: %s\n", Pa_GetErrorText(err));
        return 1;
    }
    
    err = Pa_OpenDefaultStream(&stream,
                               NUM_CHANNELS,
                               0,
                               paFloat32,
                               SAMPLE_RATE,
                               FRAMES_PER_BUFFER,
                               audioCallback,
                               NULL);
    
    if (err != paNoError) {
        printf("PortAudio error: %s\n", Pa_GetErrorText(err));
        Pa_Terminate();
        return 1;
    }
    
    err = Pa_StartStream(stream);
    if (err != paNoError) {
        printf("PortAudio error: %s\n", Pa_GetErrorText(err));
        Pa_CloseStream(stream);
        Pa_Terminate();
        return 1;
    }
    
    printf("\x1b[2J");
    printf("Audio-reactive donut started! Play some music!\n");
    printf("Press Ctrl+C to exit.\n");
    sleep(2);
    
    float A = 0, B = 0;
    
    while (1) {
        float base_speed = 0.005;
        
        float speed_multiplier = 1.0 + audio_energy * 4.0;
        
        float wobble = bass_energy * 0.3;
        
        float size_mod = 1.0 + bass_energy * 0.3;
        
        float distortion = audio_energy * 0.2;
        
        A += base_speed * speed_multiplier * (1.0 + wobble);
        B += base_speed * 0.7 * speed_multiplier;
        
        if (bass_energy > 0.7) {
            A += 0.02;
            B += 0.01;
        }
        
        render_frame(A, B, distortion, size_mod);
        usleep(30000);
    }
    
    Pa_CloseStream(stream);
    Pa_Terminate();
    
    return 0;
}