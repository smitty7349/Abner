/* eslint-disable */
/**
 * Generated `api` utility.
 *
 * THIS CODE IS AUTOMATICALLY GENERATED.
 *
 * To regenerate, run `npx convex dev`.
 * @module
 */

import type * as auth from "../auth.js";
import type * as banner from "../banner.js";
import type * as battle from "../battle.js";
import type * as campaign from "../campaign.js";
import type * as crons from "../crons.js";
import type * as email from "../email.js";
import type * as engine from "../engine.js";
import type * as frames from "../frames.js";
import type * as http from "../http.js";
import type * as players from "../players.js";
import type * as rooms from "../rooms.js";

import type {
  ApiFromModules,
  FilterApi,
  FunctionReference,
} from "convex/server";

declare const fullApi: ApiFromModules<{
  auth: typeof auth;
  banner: typeof banner;
  battle: typeof battle;
  campaign: typeof campaign;
  crons: typeof crons;
  email: typeof email;
  engine: typeof engine;
  frames: typeof frames;
  http: typeof http;
  players: typeof players;
  rooms: typeof rooms;
}>;

/**
 * A utility for referencing Convex functions in your app's public API.
 *
 * Usage:
 * ```js
 * const myFunctionReference = api.myModule.myFunction;
 * ```
 */
export declare const api: FilterApi<
  typeof fullApi,
  FunctionReference<any, "public">
>;

/**
 * A utility for referencing Convex functions in your app's internal API.
 *
 * Usage:
 * ```js
 * const myFunctionReference = internal.myModule.myFunction;
 * ```
 */
export declare const internal: FilterApi<
  typeof fullApi,
  FunctionReference<any, "internal">
>;

export declare const components: {
  betterAuth: import("@convex-dev/better-auth/_generated/component.js").ComponentApi<"betterAuth">;
};
