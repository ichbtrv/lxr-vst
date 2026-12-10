import { useEffect, useState } from "react"
import { PageEditor } from "@/components/page-editor"
import { Sequencer } from "@/components/sequencer"
import { Button } from "@/components/ui/button"
import {
  DropdownMenu,
  DropdownMenuContent,
  DropdownMenuItem,
  DropdownMenuLabel,
  DropdownMenuSeparator,
  DropdownMenuTrigger,
} from "@/components/ui/dropdown-menu"
import { Tabs, TabsContent, TabsList, TabsTrigger } from "@/components/ui/tabs"
import { engine, inPlugin, type EngineState, type Model } from "@/lib/engine"
import { cn } from "@/lib/utils"

const POLL_MS = 33

function useEngine() {
  const [model, setModel] = useState<Model | null>(null)
  const [state, setState] = useState<EngineState | null>(null)

  useEffect(() => {
    if (!inPlugin) return
    let live = true
    engine.model().then((m) => live && setModel(m))
    const poll = async () => {
      while (live) {
        const started = performance.now()
        try {
          const s = await engine.state()
          if (live) setState(s)
        } catch {
          // The editor is closing.
        }
        await new Promise((r) => setTimeout(r, Math.max(0, POLL_MS - (performance.now() - started))))
      }
    }
    poll()
    return () => {
      live = false
    }
  }, [])

  return { model, state }
}

function Notice({ children }: { children: React.ReactNode }) {
  return <div className="flex h-full items-center justify-center font-mono text-[11px] uppercase tracking-wider text-muted">{children}</div>
}

function Readout({ label, children, className }: { label: string; children: React.ReactNode; className?: string }) {
  return (
    <div className={cn("flex flex-col justify-center border-l px-4", className)}>
      <span className="font-mono text-[9px] uppercase tracking-wider text-muted">{label}</span>
      <span className="font-mono text-[18px] leading-tight tabular-nums">{children}</span>
    </div>
  )
}

function PatternPicker({ state, count }: { state: EngineState; count: number }) {
  const active = state.pattern ?? 0
  const pending = state.pendingPattern ?? active
  return (
    <DropdownMenu>
      <DropdownMenuTrigger className="flex flex-col justify-center border-l px-4 text-left outline-none hover:bg-raised/50">
        <span className="font-mono text-[9px] uppercase tracking-wider text-muted">Pattern</span>
        <span className="font-mono text-[18px] leading-tight tabular-nums">
          {String(active + 1).padStart(2, "0")}
          {pending !== active && <span className="text-play"> → {String(pending + 1).padStart(2, "0")}</span>}
        </span>
      </DropdownMenuTrigger>
      <DropdownMenuContent align="start" className="p-2">
        <DropdownMenuLabel>Next pattern, switches at the end of the bar</DropdownMenuLabel>
        <div className="grid grid-cols-8 gap-1">
          {Array.from({ length: count }, (_, p) => (
            <Button
              key={p}
              size="icon"
              className="size-7"
              variant={p === active ? "active" : "default"}
              onClick={() => engine.selectPattern(p)}
            >
              {p + 1}
            </Button>
          ))}
        </div>
      </DropdownMenuContent>
    </DropdownMenu>
  )
}

function CardMenu({ card }: { card: string }) {
  return (
    <DropdownMenu>
      <DropdownMenuTrigger className="flex flex-col justify-center border-l px-4 text-left outline-none hover:bg-raised/50">
        <span className="font-mono text-[9px] uppercase tracking-wider text-muted">Card</span>
        <span className="max-w-40 truncate text-[13px] leading-tight">{card || "Init kit"}</span>
      </DropdownMenuTrigger>
      <DropdownMenuContent align="end">
        <DropdownMenuLabel>{card ? `Card folder: ${card}` : "No card folder"}</DropdownMenuLabel>
        <DropdownMenuSeparator />
        <DropdownMenuItem onSelect={() => engine.chooseCard()}>Load card folder…</DropdownMenuItem>
        <DropdownMenuItem onSelect={() => engine.resetKit()}>Start over with the init kit</DropdownMenuItem>
      </DropdownMenuContent>
    </DropdownMenu>
  )
}

export default function App() {
  const { model, state } = useEngine()
  const [track, setTrack] = useState(0)

  if (!inPlugin) return <Notice>Open this page inside Lexy II</Notice>
  if (!state || !model) return <Notice>Starting engine…</Notice>
  if (!state.ownsEngine) return <Notice>Another Lexy II in this session already plays the engine</Notice>

  const selectTrack = (t: number) => {
    setTrack(t)
    engine.selectTrack(t)
  }
  const voice = model.tracks[track]

  return (
    <div className="flex h-full flex-col">
      <header className="flex h-12 shrink-0 items-stretch border-b bg-panel">
        <div className="flex items-baseline gap-2 self-center px-4">
          <span className="text-[15px] font-semibold tracking-tight">Lexy</span>
          <span className="text-[15px] text-muted">II</span>
        </div>
        <div className="flex-1" />
        <div className="flex items-center gap-3 border-l px-4">
          <span className={cn("size-2 rounded-full", state.running ? "bg-play" : "bg-faint")} />
          {state.hostPlaying ? (
            <span className="font-mono text-[10px] uppercase tracking-wider text-muted">Host transport</span>
          ) : (
            <Button variant={state.running ? "active" : "default"} className="w-16" onClick={() => engine.play(!state.running)}>
              {state.running ? "Stop" : "Play"}
            </Button>
          )}
        </div>
        <Readout label="Tempo">{state.bpm}</Readout>
        <PatternPicker state={state} count={model.patterns} />
        <CardMenu card={state.card} />
      </header>

      <main className="flex min-h-0 flex-1 flex-col">
        <Sequencer model={model} state={state} track={track} onSelectTrack={selectTrack} />

        <div className="grid min-h-0 flex-1 grid-cols-[3fr_2fr]">
          <div className="border-r">
            <PageEditor
              key={track}
              page={voice.page}
              state={state}
              title={
                <>
                  <span className="font-semibold">{voice.name}</span>
                  <span className="text-muted">Sound</span>
                </>
              }
            />
          </div>
          <Tabs defaultValue={model.kitPages[0]?.id} className="flex min-h-0 flex-col">
            <TabsList className="bg-panel">
              {model.kitPages.map((p) => (
                <TabsTrigger key={p.id} value={p.id}>
                  {p.label}
                </TabsTrigger>
              ))}
            </TabsList>
            {model.kitPages.map((p) => (
              <TabsContent key={p.id} value={p.id} className="min-h-0">
                <PageEditor page={p} state={state} />
              </TabsContent>
            ))}
          </Tabs>
        </div>
      </main>
    </div>
  )
}
