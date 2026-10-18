import type * as React from 'react';

export type IconName = 'rec' | 'play' | 'stop' | 'break' | 'loop' | 'undo' | 'next' | 'bass' | 'pompe' | 'solo' | 'drums' | 'wave' | 'space';
export type LayerState = 'empty' | 'ready' | 'armed' | 'rec' | 'loop' | 'break' | 'muted';
export type CueName = 'count' | 'armed' | 'rec' | 'closed' | 'undo' | 'break' | 'fin' | 'error';

/** Знак и вордмарк. `scale` — целое число, во сколько раз увеличен арт-пиксель. */
export interface LogoProps { kind?: 'lockup' | 'mark' | 'wordmark'; scale?: number; tone?: 'brass' | 'ink' | 'mono'; className?: string }
export declare function Logo(props: LogoProps): React.ReactElement;

/** Иконка 8×8 цветом текста. `size` кратно 8. */
export interface IconProps { name: IconName; size?: 8 | 16 | 32 | 48 | number; title?: string; className?: string; style?: React.CSSProperties }
export declare function Icon(props: IconProps): React.ReactElement | null;

export interface ButtonProps extends React.ButtonHTMLAttributes<HTMLButtonElement> { variant?: 'quiet' | 'brass' | 'velvet'; size?: 'md' | 'lg'; icon?: IconName; pressed?: boolean }
export declare function Button(props: ButtonProps): React.ReactElement;

export interface StateBadgeProps { state?: LayerState; bpm?: number; children?: React.ReactNode; className?: string }
export declare function StateBadge(props: StateBadgeProps): React.ReactElement;

export interface PanelProps { title?: React.ReactNode; aside?: React.ReactNode; children?: React.ReactNode; className?: string; style?: React.CSSProperties }
export declare function Panel(props: PanelProps): React.ReactElement;

/** Что случится по пробелу. `armed` — нажатие принято и ждёт доли (число — сколько долей осталось). `hold` — 0…1. */
export interface SpaceKeyProps { cue: React.ReactNode; armed?: boolean | number; hold?: number; label?: string; holdLabel?: string; pressed?: boolean; idle?: boolean; bpm?: number; className?: string }
export declare function SpaceKey(props: SpaceKeyProps): React.ReactElement;

export interface BeatCounterProps { bar: number; beat: number; beats?: number; flash?: boolean; label?: string | false; className?: string }
export declare function BeatCounter(props: BeatCounterProps): React.ReactElement;

/** `pos` — позиция в тактах от 0 до `bars`. */
export interface KvadratStripProps { bars?: number; pos?: number; section?: string; state?: 'loop' | 'rec' | 'armed' | 'empty'; label?: string; className?: string }
export declare function KvadratStrip(props: KvadratStripProps): React.ReactElement;

export interface Cue { label: string; icon?: IconName }
export interface CueRailProps { cues: Cue[]; current: number; className?: string }
export declare function CueRail(props: CueRailProps): React.ReactElement;

export interface LayerTrackProps { kind: 'bass' | 'pompe' | 'drums' | 'solo'; name: string; note?: string; state?: LayerState; wave?: number[]; bpm?: number; className?: string }
export declare function LayerTrack(props: LayerTrackProps): React.ReactElement;

export interface SetlistRowProps { n: number; title: string; keySig?: string; tempo?: number; form?: string; meta?: string; state?: 'current' | 'next' | 'done' | 'later'; tag?: string; className?: string }
export declare function SetlistRow(props: SetlistRowProps): React.ReactElement;

export interface LevelMeterProps { level: number; peak?: number; segments?: number; label?: string; className?: string }
export declare function LevelMeter(props: LevelMeterProps): React.ReactElement;

export interface CueKitProps { only?: CueName[]; notes?: boolean; className?: string }
export declare function CueKit(props: CueKitProps): React.ReactElement;

export type DjangoPose = 'idle0' | 'idle1' | 'run0' | 'run1' | 'run2' | 'jump' | 'strum0' | 'strum1' | 'look' | 'bow' | 'bonk';
export interface DjangoSpriteProps { pose?: DjangoPose; scale?: number; flip?: boolean; smoke?: boolean; label?: string; className?: string; style?: React.CSSProperties }
export declare function DjangoSprite(props: DjangoSpriteProps): React.ReactElement;

export interface BeatInfo { beat: number; bar: number; beatInBar: number; downbeat: boolean; top: boolean }
/** Сцена-платформер на canvas. Новый `event.id` запускает реакцию `event.type`. */
export interface DjangoStageProps {
  bpm?: number; bars?: number; beats?: number; mode?: 'idle' | 'rec' | 'loop' | 'fin'; armed?: boolean;
  event?: { type: 'rec' | 'closed' | 'break' | 'undo' | 'next' | 'fin' | 'error'; id: number } | null;
  onBeat?: (info: BeatInfo) => void; pos?: number; height?: number; scale?: number; jump?: number; tileH?: number; label?: string;
  className?: string; style?: React.CSSProperties;
}
export declare function DjangoStage(props: DjangoStageProps): React.ReactElement;

/** Проиграть сигнал интерфейса (WebAudio: пульс, треугольник, шум). Вызывать после жеста пользователя. */
export declare function playCue(name: CueName): void;

declare global {
  interface Window {
    Tremoloop: {
      Logo: typeof Logo; Icon: typeof Icon & { names: IconName[] }; Button: typeof Button; StateBadge: typeof StateBadge;
      Panel: typeof Panel; SpaceKey: typeof SpaceKey; BeatCounter: typeof BeatCounter; KvadratStrip: typeof KvadratStrip;
      CueRail: typeof CueRail; LayerTrack: typeof LayerTrack; SetlistRow: typeof SetlistRow; LevelMeter: typeof LevelMeter;
      CueKit: typeof CueKit; DjangoSprite: typeof DjangoSprite; DjangoStage: typeof DjangoStage; playCue: typeof playCue; djangoPoses: DjangoPose[];
      cues: Record<CueName, { label: string; note: string; plan: Array<{ f?: number; at: number; dur: number; type?: 'pulse' | 'triangle' | 'noise'; duty?: number; vol?: number }> }>;
    };
  }
}
