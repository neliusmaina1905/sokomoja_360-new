// models/MovementPermit.js
import mongoose from 'mongoose';
const { Schema } = mongoose;

const MovementPermitSchema = new Schema({
  county:        { type: String, required: true },
  goodsType:     { type: String, required: true }, // e.g. “Livestock”, “Grain”
  quantity:      { type: Number, required: true },
  origin:        { type: String, required: true },
  destination:   { type: String, required: true },
  feeAmount:     { type: Number, required: true },
  paymentRef:    { type: String },
  issuedAt:      { type: Date },
  expiresAt:     { type: Date },
  status:        { type: String, enum: ['draft','pending','issued','expired'], default: 'draft' },
  createdBy:     { type: Schema.Types.ObjectId, ref: 'User', required: true },
}, { timestamps: true });

export default mongoose.models.MovementPermit 
  || mongoose.model('MovementPermit', MovementPermitSchema);
