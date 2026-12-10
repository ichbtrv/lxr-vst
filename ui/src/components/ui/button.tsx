import { cva, type VariantProps } from "class-variance-authority"
import type { ComponentProps } from "react"
import { cn } from "@/lib/utils"

const buttonVariants = cva(
  "inline-flex items-center justify-center gap-1.5 whitespace-nowrap rounded-full border text-[12px] font-medium transition-colors outline-none focus-visible:border-rim disabled:opacity-40",
  {
    variants: {
      variant: {
        default: "border-foreground/80 text-foreground hover:lit",
        ghost: "border-transparent text-muted hover:text-foreground",
        active: "lit",
      },
      size: {
        default: "h-7 px-3",
        sm: "h-6 px-2.5",
        icon: "size-6",
      },
    },
    defaultVariants: { variant: "default", size: "default" },
  },
)

export function Button({ className, variant, size, ...props }: ComponentProps<"button"> & VariantProps<typeof buttonVariants>) {
  return <button className={cn(buttonVariants({ variant, size }), className)} {...props} />
}
