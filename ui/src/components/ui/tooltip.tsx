import { Tooltip as Tip } from "radix-ui"
import type { ReactNode } from "react"

export const TooltipProvider = ({ children }: { children: ReactNode }) => (
  <Tip.Provider delayDuration={500} skipDelayDuration={200}>
    {children}
  </Tip.Provider>
)

export function Tooltip({ content, children }: { content: ReactNode; children: ReactNode }) {
  return (
    <Tip.Root>
      <Tip.Trigger asChild>{children}</Tip.Trigger>
      <Tip.Portal>
        <Tip.Content
          side="top"
          sideOffset={6}
          collisionPadding={8}
          className="z-50 max-w-64 rounded-md border bg-background px-3 py-2 text-[12px] leading-snug shadow-[0_8px_24px_rgb(24_24_26/0.08)]"
        >
          {content}
        </Tip.Content>
      </Tip.Portal>
    </Tip.Root>
  )
}
