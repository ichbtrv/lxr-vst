import { cva, type VariantProps } from "class-variance-authority"
import type { ComponentProps } from "react"
import { cn } from "@/lib/utils"

const buttonVariants = cva(
  "inline-flex items-center justify-center gap-1.5 whitespace-nowrap rounded-sm border font-mono text-[11px] uppercase tracking-wider transition-colors outline-none focus-visible:border-accent disabled:opacity-40",
  {
    variants: {
      variant: {
        default: "border-border bg-raised text-foreground hover:border-border-strong",
        ghost: "border-transparent text-muted hover:text-foreground",
        active: "border-accent bg-accent-dim/50 text-foreground",
      },
      size: {
        default: "h-7 px-2.5",
        sm: "h-6 px-2",
        icon: "size-6",
      },
    },
    defaultVariants: { variant: "default", size: "default" },
  },
)

export function Button({ className, variant, size, ...props }: ComponentProps<"button"> & VariantProps<typeof buttonVariants>) {
  return <button className={cn(buttonVariants({ variant, size }), className)} {...props} />
}
