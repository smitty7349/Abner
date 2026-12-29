import {createClient, type GenericCtx} from '@convex-dev/better-auth';
import {convex, crossDomain} from '@convex-dev/better-auth/plugins';
import {betterAuth} from 'better-auth/minimal';
import {APIError,createAuthMiddleware} from 'better-auth/api';
import {emailOTP} from 'better-auth/plugins/email-otp';
import {components} from './_generated/api';
import type {DataModel} from './_generated/dataModel';
import {codeLifetime,deliverEmail,signInEmail} from './email';
import authConfig from './auth.config';

export const accounts = createClient<DataModel>(components.betterAuth);
export const createAuth = (ctx:GenericCtx<DataModel>) => {
  const siteUrl=process.env.SITE_URL!.trim();
  // registerRoutes creates a new auth instance for each HTTP request.
  // The OTP plugin catches transport errors, so check acceptance in the
  // response hook before advancing the player to the code entry screen.
  let deliveryFailed=false;
  return betterAuth({
    appName:'Abner Worlds',
    baseURL:process.env.CONVEX_SITE_URL, trustedOrigins:[siteUrl],
    database:accounts.adapter(ctx),
    hooks:{after:createAuthMiddleware(async()=>{
      if(deliveryFailed)throw new APIError('SERVICE_UNAVAILABLE',{message:'Email delivery unavailable. Try again later.'});
    })},
    rateLimit:{enabled:true,storage:'database',window:60,max:100},
    plugins:[crossDomain({siteUrl}),convex({authConfig}),emailOTP({
      otpLength:6, expiresIn:codeLifetime, allowedAttempts:5, storeOTP:'hashed',
      rateLimit:{window:60,max:3},
      async sendVerificationOTP({email,otp,type}){
        deliveryFailed=true;
        if(type!=='sign-in')return;
        deliveryFailed=!(await deliverEmail(email,signInEmail(otp)));
      }
    })]
  });
};
