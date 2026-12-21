// Presentation-only transitions for the Atelier interface.
// No app state, commands or host contracts are owned by this module.
export function createAtelierMotion(root, content) {
  const gsap = globalThis.gsap;
  if (!gsap || typeof gsap.timeline !== "function") {
    return { render() {}, dispose() {} };
  }

  let timeline = null;
  let signature = "";
  const media = gsap.matchMedia();

  function stop() {
    timeline?.kill();
    timeline = null;
  }

  media.add("(prefers-reduced-motion: no-preference)", () => {
    root.classList.add("atelier-motion");
    return () => root.classList.remove("atelier-motion");
  });
  media.add("(prefers-reduced-motion: reduce)", () => {
    root.classList.remove("atelier-motion");
    stop();
  });

  function motionAllowed() {
    return root.classList.contains("atelier-motion");
  }

  function animateHome() {
    const preview = content.querySelector(".HomeRoot .preview.current");
    const title = content.querySelector(".HomeHoverOverlay .HoverTitle");
    const details = gsap.utils.toArray(".HomeHoverOverlay .CardActions, .HomeHoverOverlay .HoverMetaRow", content);
    const navigation = content.querySelector(".HomeModuleTabs");
    const search = content.querySelector(".ModuleSearch");
    const dots = content.querySelector(".HomeDots");
    const arrows = gsap.utils.toArray(".home-arrow", content);

    timeline = gsap.timeline({
      defaults: { ease: "power2.out", overwrite: "auto" },
    });

    if (preview) {
      timeline.fromTo(
        preview,
        { scale: 1.018, opacity: 0.78 },
        { scale: 1, opacity: 1, duration: 0.9, ease: "power3.out", clearProps: "transform,opacity" },
        0,
      );
    }
    if (navigation) {
      timeline.fromTo(
        navigation,
        { y: -8, opacity: 0.58 },
        { y: 0, opacity: 1, duration: 0.36, clearProps: "transform,opacity" },
        0.04,
      );
    }
    if (search) {
      timeline.fromTo(
        search,
        { y: -6, opacity: 0.58 },
        { y: 0, opacity: 1, duration: 0.34, clearProps: "transform,opacity" },
        0.1,
      );
    }
    if (title) {
      timeline.fromTo(
        title,
        { y: 20, opacity: 0.48 },
        { y: 0, opacity: 1, duration: 0.56, clearProps: "transform,opacity" },
        0.14,
      );
    }
    if (details.length) {
      timeline.fromTo(
        details,
        { y: 12, opacity: 0.5 },
        { y: 0, opacity: 1, duration: 0.38, stagger: 0.07, clearProps: "transform,opacity" },
        0.25,
      );
    }
    if (dots) {
      timeline.fromTo(
        dots,
        { opacity: 0.42 },
        { opacity: 1, duration: 0.3, clearProps: "opacity" },
        0.36,
      );
    }
    if (arrows.length) {
      timeline.fromTo(
        arrows,
        { opacity: 0.42 },
        { opacity: 1, duration: 0.26, stagger: 0.05, clearProps: "opacity" },
        0.36,
      );
    }
  }

  function animateCatalog() {
    const cards = gsap.utils.toArray(".CardGrid > .Card", content).slice(0, 24);
    if (!cards.length) return;
    timeline = gsap.timeline({
      defaults: { ease: "power2.out", overwrite: "auto" },
    }).fromTo(
      cards,
      { y: 12, opacity: 0.58 },
      {
        y: 0,
        opacity: 1,
        duration: 0.38,
        stagger: 0.025,
        clearProps: "transform,opacity",
      },
      0.03,
    );
  }

  function render(state, tab = "") {
    if (!motionAllowed()) return;
    const hero = content.querySelector(".HomeRoot .preview.current")?.dataset.wallpaperHero || "";
    const nextSignature = [state.view, tab, hero].join("|");
    if (nextSignature === signature) return;
    signature = nextSignature;
    stop();

    if (state.view === "home" && content.querySelector(".HomeRoot")) {
      animateHome();
    } else if (!content.querySelector(".settings--sidebar, .application-settings")) {
      animateCatalog();
    }
  }

  return {
    render,
    dispose() {
      stop();
      media.revert();
      root.classList.remove("atelier-motion");
    },
  };
}
