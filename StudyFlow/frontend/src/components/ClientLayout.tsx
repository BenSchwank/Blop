"use client";

import { useState, useEffect } from "react";
import { usePathname } from "next/navigation";
import Sidebar from "@/components/Sidebar";
import MobileNav from "@/components/MobileNav";
import CommandMenu from "@/components/CommandMenu";
import GlobalQueueStatus from "@/components/GlobalQueueStatus";
import XpStreakHud from "@/components/XpStreakHud";

export default function ClientLayout({
    children,
}: {
    children: React.ReactNode;
}) {
    const pathname = usePathname();
    const isAuthPage = pathname === "/login" || pathname === "/datenschutz";

    // Sidebar starts expanded by default on desktop
    const [sidebarCollapsed, setSidebarCollapsed] = useState(false);

    // Persist preference across navigation
    useEffect(() => {
        const saved = sessionStorage.getItem("sidebarCollapsed");
        if (saved !== null) {
            setSidebarCollapsed(saved === "true");
        }
    }, []);

    const toggleSidebar = () => {
        const next = !sidebarCollapsed;
        setSidebarCollapsed(next);
        sessionStorage.setItem("sidebarCollapsed", String(next));
    };

    // For Auth pages (login/datenschutz), render WITHOUT sidebar
    if (isAuthPage) {
        return (
            <div className="flex min-h-screen bg-[#131313]">
                <main className="flex-1 min-h-screen relative">{children}</main>
            </div>
        );
    }

    return (
        <div className="flex min-h-screen bg-[#131313] md:gap-1.5 md:p-1.5">
            {/* Command Menu Modal (Ctrl/Cmd+K) */}
            <CommandMenu />

            {/* Sidebar panel (visible on desktop) */}
            <div className="hidden md:flex shrink-0 ml-0 pl-0">
                <Sidebar isCollapsed={sidebarCollapsed} onToggle={toggleSidebar} />
            </div>

            {/* Main content floats as a rounded graphite sheet */}
            <main
                className="flex-1 min-w-0 min-h-screen md:min-h-[calc(100vh-12px)] overflow-x-hidden bg-[#202020] md:rounded-[14px] md:border md:border-white/[0.06] pb-[var(--mobile-nav-reserve)] md:pb-0 print:pb-0 print:rounded-none print:border-0 transition-all duration-300 relative"
            >
                <div className="flex justify-end px-3 sm:px-4 pt-2 sm:pt-3 no-print">
                    <XpStreakHud />
                </div>
                {children}
            </main>

            <GlobalQueueStatus />

            <MobileNav />
        </div>
    );
}
