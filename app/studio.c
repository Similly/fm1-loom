/* SPDX-License-Identifier: MPL-2.0
 * USB6: 11 read, 12 stopped save, 14 RAM edit. One bounded object per request.
 * No pointers or flash addresses on the wire. The packet includes the old
 * object's checksum and the new object's checksum, both bound to its address.
 * io_buf is borrowed only until save_project takes it back. */
static int studio_object(int kind, int t, int pt, int x, uint8_t *b, int write)
{
    if (t > MODT_MST || pt >= NPATT) return -1;
    tpat_t *tp = &pats.pat[t <= AUX_BRAIN ? t : 0][pt];
    int engine = t < NTRK ? proj.trk[t].par[TP_ENGINE] : 255;
    if (!write) { b[0] = proj_slot; b[1] = engine; }
    else if (b[0] != proj_slot || b[1] != engine) return -3;
    b += 2;
    if (kind == 7 && !write) {
        b[0]=playing(); b[1]=sel_trk(); b[2]=cur_scene();
        b[3]=t<NSEQT ? seq.ppat[t] : 255;
        b[4]=t<NSEQT ? eng_step[t] : 255;
        b[5]=seq.mod_pat; b[6]=ui.dirty | ((proj.rsv[2] & AUTOSAVE_OFF) ? 0 : 2);
        return 9;
    }
    if (kind == 0) { /* 16 steps. Keep conditions, tricks and per-sound metadata in place. */
        if (t > AUX_BRAIN || x >= 16) return -1;
        int drum = t < NTRK && is_drum(t), start = x * 16;
        if (!write) {
            b[0] = tp->nst;
            for (int i = 0; i < 16; i++) memcpy(b+1+i*7, pst(tp,start+i), 7);
        } else {
            int need = 0;
            for (int i = 0; i < 16; i++) {
                uint8_t *a = b+1+i*7;
                if (drum ? (a[1] > 7 || a[2] || a[3]) : ((a[0]|a[1]|a[2]|a[3]) > 127)) return -1;
                if (a[4] > 127 || a[5] > LEN_MAX || (int8_t)a[6] < -12 || (int8_t)a[6] > 12) return -1;
                need |= memcmp(a,pst(tp,start+i),7) != 0;
            }
            undo_pat(t,pt,0);
            if (need && !pat_has(tp,start) && !pat_pages_free(&pats)) return -4;
            if (need) for (int i = 0; i < 16; i++) memcpy(pstw(tp,start+i),b+1+i*7,7);
            tp->nst = b[0];
            if (tp->lstart >= tp_len(tp)) tp->lstart = 0;
            if (tp->lend > tp_len(tp)) tp->lend = 0;
            if (!playing() && cur_pat(t) == pt) seq_cue_pattern(&seq,t,pt);
        }
        return 115;
    }
    if (kind == 1) { /* scene, bars, ending (rise + 4 * tail) */
        song_t *sg = &pats.song;
        if (!write) {
            b[0] = sg->len; b[1] = sg->loop;
            memset(b+2,0,3*NSONG);
            for (int i=0;i<sg->len;i++) {
                song_slot_t *sl = &sg->slot[i];
                b[2+i*3]=sl->scene; b[3+i*3]=sl->rep; b[4+i*3]=sl->rise+4*slot_tail(sl);
            }
        } else {
            if (b[0]>NSONG || b[1]>1) return -1;
            for (int i=0;i<b[0];i++)
                if (b[2+i*3]>=NSCENE || !b[3+i*3] || b[3+i*3]>SONG_BARS || b[4+i*3]>15) return -1;
            undo_arr();
            sg->len=b[0]; sg->loop=b[1];
            for (int i=0;i<sg->len;i++) {
                song_slot_t *sl=&sg->slot[i];
                sl->scene=b[2+i*3]; sl->rep=b[3+i*3]; sl->rise=b[4+i*3]&3; slot_tail_set(sl,b[4+i*3]>>2);
            }
            if (ui.name_slot>sg->len) ui.name_slot=sg->len;
        }
        return 196;
    }
    if (kind == 2) {
        if (x>=NSCENE) return -1;
        scene_t *sc=&pats.scene[x];
        if (!write) {
            memcpy(b,sc->pat,NSEQT); b[10]=pats.scene_mod[x];
            b[11]=sc->mute; b[12]=sc->mute>>8; b[13]=sc->used;
        } else {
            if (b[10]>NPATT || b[12]>7 || !b[13] || b[13]>1) return -1;
            for (int i=0;i<NSEQT;i++) if (b[i]>=NPATT && !(i<NTRK && b[i]==PAT_NONE)) return -1;
            undo_arr();
            if (!sc->used) *sc=pats.scene[cur_scene()];
            memcpy(sc->pat,b,NSEQT); sc->used=1; pats.scene_mod[x]=b[10];
            sc->mute=b[11]+256*b[12];
            if (x==cur_scene()) engine_scene(x,SCENE_NOW);
        }
        return 16;
    }
    if (kind == 5 && !write) { /* live scene and existing lane addresses */
        b[0]=cur_scene(); for (int i=0;i<NSEQT;i++) b[i+1]=seq.ppat[i];
        for (int i=0;i<NSCENE;i++) b[11+i]=pats.scene[i].used;
        int n=43;
        for (int i=0;i<NLANE;i++) {
            lane_t *l=&pats.lane[i];
            if (!l->used || l->param>=NTP) continue;
            if (x ? !(lane_is_mod(l) && !lane_page(l) && lane_mod_pat(l)==pt && lane_mod_tgt(l)==t) : !(l->trk==t && l->pat==pt)) continue;
            int duplicate=0;
            for (int j=43;j<n;j+=3) if (b[j+1]+256*b[j+2]==l->param) duplicate=1;
            if (duplicate) continue;
            if (n+3>300) break;
            b[n++]=x ? lane_mod_tgt(l) : t; b[n++]=l->param; b[n++]=l->param>>8;
        }
        return n+2;
    }
    if (kind==6 && !write) { /* enumerate valid targets using the same metadata as Learn */
        int n=2, limit=t==MODT_MST ? NMS : NTP;
        if (t>=NTRK && t!=AUX_FX1 && t!=AUX_FX2 && t!=MODT_MST) return -1;
        uint8_t pages[24], listed[(NTP+7)/8]={0};
        int count=mod_pages(t,pages);
        for (int i=0;i<count;i++) for (int j=0;j<4;j++) {
            int id=mod_page_param(t,pages[i],j);
            if (id>=0 && id<limit) listed[id/8]|=1<<(id%8);
        }
        b[0]=255; b[1]=255;
        for (; x<limit; x++) {
            if (!(listed[x/8] & (1<<(x%8))) && !(t<NTRK && is_drum(t) && tp_dkey(x)>=0)) continue;
            if (!mod_target_ok(t,x)) continue;
            if (n>270) { b[0]=x; b[1]=x>>8; break; }
            b[n++]=x; b[n++]=x>>8;
            char name[64];
            mod_tgt_name(t,x,name);
            for (int j=0;j<28 && name[j];j++) b[n++]=name[j];
            b[n++]=0;
        }
        return n+2;
    }
    int mod=kind==4;
    if ((!mod && (kind!=3 || t>=NTRK)) || !mod_target_ok(t,x)) return -1;
    int lo=mod_lo(t,x), hi=mod_hi(t,x);
    if (hi>254) hi=254;
    int k=mod ? mod_lane_find(pats.lane,pt,t,x) : -1;
    if (!write) {
        b[0]=mod ? pats.mod[pt].nst : tp->nst;
        b[1]=mod ? (k<0 ? 0 : lane_shape(&pats.lane[k])) : tp->shape;
        b[2]=lo; b[3]=hi;
    } else if ((!mod && b[0]!=tp->nst) || b[1]>(mod ? NLS-1 : 100) || b[2]!=lo || b[3]!=hi) return -1;
    int need=0, any=0;
    for (int i=0;i<NSTEP;i+=PAGE_STEPS) {
        int j=mod ? mod_lane_pg(pats.lane,k,i) : lfind(t,pt,x,i);
        uint8_t *v=b+4+i;
        if (!write) {
            if (j<0) memset(v,LOCK_NONE,PAGE_STEPS);
            else memcpy(v,pats.lane[j].val,PAGE_STEPS);
        } else {
            int used=0;
            for (int h=0;h<PAGE_STEPS;h++) if (v[h]!=LOCK_NONE) {
                if (v[h]<lo || v[h]>hi) return -1;
                used=1;
            }
            need+=j<0 && (used || (mod && !i));
            any|=used;
        }
    }
    if (write) {
        if (need+lane_count(pats.lane)>NLANE && any) return -4;
        if (mod) {
            if (any && k<0) k=mod_lane_add(pats.lane,pt,t,x,b[1]);
            if (any && k<0) return -4;
            if (k>=0) {
                if (!any) mod_lane_drop(pats.lane,k,0);
                else pats.lane[k].pat=pt|lane_shape_bits(b[1]);
            }
            pats.mod[pt].nst=b[0]; seq.mod_edit=1;
        } else {
            undo_pat(t,pt,0); tp->shape=b[1];
        }
        for (int i=0;i<NSTEP;i++) {
            int v=b[4+i];
            if (!mod) step_val_put(t,pt,x,i,v);
            else if (any) {
                int j=v==LOCK_NONE ? mod_lane_pg(pats.lane,k,i) : mod_lane_pgw(pats.lane,k,i);
                if (j>=0) pats.lane[j].val[LV(i)]=v;
            }
        }
    }
    return 262;
}

static void studio_frame(const uint8_t *p, unsigned n)
{
    int rc=2, size=0;
    uint8_t *buf=io_buf+5;
    int live=p[3]==14;
    int editable=p[5]==0 || p[5]==3 || p[5]==4;
    if ((p[3]==11 || (live ? editable : !playing())) &&
        !ui.ask && !seq.rec && !seq.rec_wait && !ui.rec_armed && !sb_open && !store_held && proj_slot<NPROJ) {
        int x=rp_arg(p+7,2);
        memcpy(io_buf,p+5,5);
        size=studio_object(p[5],p[6],p[9],x,buf,0);
        rc=size<0 ? 1 : 0;
        if (!rc && p[3]!=11) {
            unsigned packed=size+(size+6)/7;
            if (n!=20+packed || p[5]>=5) rc=1;
            else if (crc32_of(io_buf,size+5)!=rp_arg(p+10,5)) rc=3;
            else {
                int length=buf[2];
                rp_unpack(p+20,packed,buf,size);
                if (crc32_of(io_buf,size+5)!=rp_arg(p+15,5)) rc=1;
                else if (live && buf[2]!=length) rc=6;
                else {
                    int result=studio_object(p[5],p[6],p[9],x,buf,1);
                    if (result<0) rc=-result;
                    else {
                        mark_dirty();
                        if (!live && save_project(proj_slot)) rc=5;
                    }
                }
            }
        }
    }
    rp_start(13); rp.b[2]=0x50; rp.b[3]=0x44;
    rp_byte(p[4]); rp_byte(rc);
    if (!rc && p[3]==11) {
        rp_num(crc32_of(io_buf,size+5),5);
        rp_pack(buf,size);
    }
    rp_end();
}
