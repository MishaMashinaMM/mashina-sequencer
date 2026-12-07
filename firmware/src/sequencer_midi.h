/* SPDX-License-Identifier: GPL-3.0-only
 * Sequencer MIDI settings and USB output state. Audio owns the output queue
 * and gate timers; the panel changes configuration only with transport off.
 * No BLE role change, MIDI echo, or flash access from the audio ISR.
 */
#define SQ_SYNC_KEY ((5u<<24)|1u)
#define SQ_SYNC_PULSE 256u
#define SQ_SYNC_STEP (6u*SQ_SYNC_PULSE)
typedef struct {uint8_t source,clock_out,transport_rx,transport_tx,note_out,channel,local,gate;} sq_midi_cfg_t;
static sq_midi_cfg_t sq_midi={0,0,1,0,0,10,1,20};
static volatile uint8_t sq_sync_wait,sq_sync_paused,sq_sync_remote,sq_sync_seen;
static uint8_t sq_sync_grid,sq_sync_config_source;
static uint32_t sq_sync_last,sq_sync_period_q8,sq_sync_phase,sq_sync_rendered;
static volatile uint16_t sq_sync_bpm;
static uint32_t sq_tx_acc;
static uint8_t sq_tx_started,sq_tx_was_running,sq_tx_channel,sq_tx_flush,sq_tx_active,sq_tx_grid,sq_tx_restart;
static uint16_t sq_tx_gate[128];
static int sq_usb_send(uint32_t pkt,uint32_t reserve);
static int sq_usb_connected(void);
static int sq_midi_valid(const sq_midi_cfg_t *c){
    return c->source<=4&&c->clock_out<=1&&c->transport_rx<=1&&c->transport_tx<=1&&c->note_out<=1&&
        c->channel>=1&&c->channel<=16&&c->local<=1&&c->gate>=5&&c->gate<=200;
}
static uint32_t sq_midi_packet(uint32_t st,uint32_t note,uint32_t vel){
    return (st>>4)|(st<<8)|(note<<16)|(vel<<24);
}
static int sq_tx_rt(uint32_t st){return sq_usb_send(15u|(st<<8),0);}
static int sq_tx_off(uint32_t note){return sq_usb_send(sq_midi_packet(0x80u|(sq_tx_channel-1u),note,0),0);}
static void sq_midi_gate_tick(uint32_t n){
    if(!sq_usb_connected()){memset(sq_tx_gate,0,sizeof sq_tx_gate);sq_tx_started=sq_tx_channel=sq_tx_flush=sq_tx_active=0;return;}
    if(!sq_tx_active){sq_tx_channel=sq_midi.channel;sq_tx_flush=0;return;}
    if(sq_tx_channel!=sq_midi.channel||!sq_midi.note_out||!sq_running||sq_sync_paused||sq_tx_flush){
        for(uint32_t j=0;j<128;j++)if(sq_tx_gate[j])sq_tx_gate[j]=1;
    }
    uint32_t pending=0;
    for(uint32_t j=0;j<128;j++)if(sq_tx_gate[j]){
        if(sq_tx_gate[j]<=n){if(sq_tx_off(j)){sq_tx_gate[j]=0;sq_tx_active--;}else{sq_tx_gate[j]=1;pending=1;}}
        else{sq_tx_gate[j]-=n;pending=1;}
    }
    if(!pending){sq_tx_channel=sq_midi.channel;sq_tx_flush=0;}
}
static void sq_midi_hit(uint32_t pad,uint32_t vel){
    if(!sq_midi.note_out||!sq_usb_connected()||sq_tx_flush||sq_tx_channel!=sq_midi.channel)return;
    /* A pattern targets pad indices. The active kit maps them to notes.
     * Pitch/layer are synthesis controls, not extra MIDI note events. */
    uint32_t note=ud_track_kit(&ud_device,0)->pad[pad].note;
    if(note>=128)return;
    if(sq_tx_gate[note]){if(!sq_tx_off(note))return;sq_tx_gate[note]=0;sq_tx_active--;}
    if(sq_usb_send(sq_midi_packet(0x90u|(sq_tx_channel-1u),note,vel),16u))
        {sq_tx_gate[note]=(uint16_t)((uint32_t)FS*sq_midi.gate/1000u);sq_tx_active++;}
}
static void sq_sync_arm(void){sq_sync_wait=sq_midi.source?1:(sq_midi.clock_out&&!sq_midi.transport_tx&&sq_usb_connected()?3:0);sq_sync_paused=0;sq_tx_flush=sq_tx_restart=1;}
static void sq_sync_reset_grid(void){
    sq_sync_seen=0;sq_sync_grid=0;sq_sync_phase=sq_sync_rendered=0;
}
static uint32_t sq_sync_bpm_display(uint32_t internal){return sq_midi.source&&sq_sync_bpm?sq_sync_bpm:internal;}
